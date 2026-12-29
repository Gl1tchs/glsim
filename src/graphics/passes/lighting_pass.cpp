#include "graphics/passes/lighting_pass.h"

#include "gpukit/types.h"
#include "graphics/render_graph.h"

namespace glsim {

struct GPULight {
	gpukit::Vec4f position_type; // xyz = position, w = type (0 = directional, 1 = point)
	gpukit::Vec4f direction_range; // xyz = direction, w = range
	gpukit::Vec4f color_intensity; // rgb = color, w = intensity
};

struct LightUBO {
	gpukit::Vec4f ambient_color;
	gpukit::Vec4f camera_pos_count; // xyz = camera_pos, w = light_count
	GPULight lights[LightingPass::MAX_LIGHTS];
};

LightingPass::LightingPass() {
	// Create Sampler
	_sampler = gpukit::sampler_create({ .min_filter = gpukit::ImageFiltering::NEAREST,
											  .mag_filter = gpukit::ImageFiltering::NEAREST })
					   .value();

	// Create Lights Uniform Buffer
	_lights_buffer = gpukit::buffer_create(sizeof(LightUBO),
			gpukit::BUFFER_USAGE_UNIFORM_BUFFER_BIT | gpukit::BUFFER_USAGE_TRANSFER_DST_BIT,
			gpukit::MemoryAllocationType::CPU)
							 .value();

	// Create Pipeline
	const GraphicsPipelineCreateInfo create_info = {
		.color_attachments = { gpukit::DataFormat::R16G16B16A16_SFLOAT },
		.enable_depth_testing = false,
		.vertex_shader = "display/fullscreen.vert.spv",
		.fragment_shader = "lighting/deferred_lighting.frag.spv",
	};
	_pipeline = GraphicsPipeline::create(create_info);
}

LightingPass::~LightingPass() {
	if (_lighting_set) {
		gpukit::uniform_set_free(_lighting_set);
	}
	if (_lights_buffer) {
		gpukit::buffer_free(_lights_buffer);
	}
	gpukit::sampler_free(_sampler);
}

void LightingPass::setup(RenderGraph& graph) {
	// Inputs
	_g_position = graph.declare_image("GBuffer_Position");
	_g_albedo = graph.declare_image("GBuffer_Albedo");
	_g_normal = graph.declare_image("GBuffer_Normal");
	_g_ssao = graph.declare_image("SSAO_Blur");

	// Output
	_scene_color_hdr =
			graph.declare_image("Scene_Color_HDR", { gpukit::DataFormat::R16G16B16A16_SFLOAT });

	// Usage
	graph.set_sampled(_g_position);
	graph.set_sampled(_g_albedo);
	graph.set_sampled(_g_normal);
	graph.set_sampled(_g_ssao);
	graph.set_render_target(_scene_color_hdr);
}

void LightingPass::execute(
		gpukit::CommandBuffer cmd, RenderGraph& graph, const RenderQueue& queue) {
	// Upload lights UBO
	{
		LightUBO* ubo = reinterpret_cast<LightUBO*>(gpukit::buffer_map(_lights_buffer).value());
		ubo->ambient_color = gpukit::Vec4f(
				queue.ambient_color.r, queue.ambient_color.g, queue.ambient_color.b, 1.0f);

		if (queue.lights.empty()) {
			// Default directional sun light when scene has no LightComponent entities
			ubo->camera_pos_count =
					gpukit::Vec4f(queue.camera_pos.x, queue.camera_pos.y, queue.camera_pos.z, 1.0f);
			ubo->lights[0].position_type = gpukit::Vec4f(0.0f, 0.0f, 0.0f, 0.0f);
			ubo->lights[0].direction_range = gpukit::Vec4f(0.5f, 1.0f, 0.5f, 0.0f);
			ubo->lights[0].color_intensity = gpukit::Vec4f(1.0f, 1.0f, 1.0f, 1.0f);
		} else {
			const uint32_t count =
					std::min<uint32_t>(static_cast<uint32_t>(queue.lights.size()), MAX_LIGHTS);
			ubo->camera_pos_count = gpukit::Vec4f(queue.camera_pos.x, queue.camera_pos.y,
					queue.camera_pos.z, static_cast<float>(count));

			for (uint32_t i = 0; i < count; ++i) {
				const auto& light = queue.lights[i];
				ubo->lights[i].position_type = gpukit::Vec4f(light.position.x, light.position.y,
						light.position.z, static_cast<float>(light.type));
				ubo->lights[i].direction_range = gpukit::Vec4f(
						light.direction.x, light.direction.y, light.direction.z, light.range);
				ubo->lights[i].color_intensity =
						gpukit::Vec4f(light.color.r, light.color.g, light.color.b, light.intensity);
			}
		}

		gpukit::buffer_unmap(_lights_buffer);
	}

	// Create if not exists
	if (!_lighting_set) {
		_update_descriptor_set(graph);
	}

	gpukit::Image target = graph.get_image(_scene_color_hdr);

	gpukit::RenderingAttachment attachment = {};
	attachment.image = target;
	attachment.load_op = gpukit::AttachmentLoadOp::CLEAR;
	attachment.store_op = gpukit::AttachmentStoreOp::STORE;
	attachment.clear_color = queue.clear_color;

	gpukit::Vec2u target_size = gpukit::image_get_size(target).value();

	gpukit::command_begin_rendering(cmd, target_size, attachment);
	{
		gpukit::command_bind_graphics_pipeline(cmd, _pipeline->pipeline);
		gpukit::command_bind_uniform_sets(cmd, _pipeline->shader, 0, _lighting_set);
		gpukit::command_draw(cmd, 6);
	}
	gpukit::command_end_rendering(cmd);
}

void LightingPass::on_resize(RenderGraph& graph, const gpukit::Vec2u& size) {
	_update_descriptor_set(graph);
}

void LightingPass::_update_descriptor_set(RenderGraph& graph) {
	if (_lighting_set) {
		gpukit::uniform_set_free(_lighting_set);
	}

	std::vector<gpukit::ShaderUniform> uniforms(5);

	// Binding 0: Albedo
	uniforms[0] = { gpukit::ShaderUniformType::SAMPLER_WITH_TEXTURE, 0,
		{ _sampler, graph.get_image(_g_albedo) } };

	// Binding 1: Normal
	uniforms[1] = { gpukit::ShaderUniformType::SAMPLER_WITH_TEXTURE, 1,
		{ _sampler, graph.get_image(_g_normal) } };

	// Binding 2: SSAO
	uniforms[2] = { gpukit::ShaderUniformType::SAMPLER_WITH_TEXTURE, 2,
		{ _sampler, graph.get_image(_g_ssao) } };

	// Binding 3: Position
	uniforms[3] = { gpukit::ShaderUniformType::SAMPLER_WITH_TEXTURE, 3,
		{ _sampler, graph.get_image(_g_position) } };

	// Binding 4: Lights UBO
	uniforms[4] = { gpukit::ShaderUniformType::UNIFORM_BUFFER, 4, { _lights_buffer } };

	_lighting_set = gpukit::uniform_set_create(uniforms, _pipeline->shader, 0).value();
}

} // namespace glsim
