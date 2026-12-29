#include "graphics/passes/fxaa_pass.h"

#include "gpukit/types.h"
#include "graphics/render_graph.h"
#include "graphics/shader_library.h"

namespace glsim {

struct FXAAPushConstants {
	gpukit::Vec2f inverse_screen_size;
	float fixed_threshold;
	float relative_threshold;
	float subpixel_quality;
};

FXAAPass::FXAAPass() {
	// Create Sampler
	_sampler = gpukit::sampler_create({ .min_filter = gpukit::ImageFiltering::NEAREST,
											  .mag_filter = gpukit::ImageFiltering::NEAREST })
					   .value();

	// Create Pipeline
	gpukit::SpirvEntry entry = {
		.byte_code = shader_library::get_spirv_data("fxaa/fxaa.comp.spv"),
		.stage = gpukit::SHADER_STAGE_COMPUTE_BIT,
	};
	_shader = gpukit::shader_create(entry).value();
	_pipeline = gpukit::compute_pipeline_create(_shader).value();
}

FXAAPass::~FXAAPass() {
	if (_fxaa_set) {
		gpukit::uniform_set_free(_fxaa_set);
	}
	gpukit::sampler_free(_sampler);

	gpukit::pipeline_free(_pipeline);
	gpukit::shader_free(_shader);
}

void FXAAPass::setup(RenderGraph& graph) {
	_scene_color_hdr = graph.declare_image("Scene_Color_HDR");
	_final_color_ldr =
			graph.declare_image("Final_Color_LDR", { gpukit::DataFormat::R16G16B16A16_SFLOAT });

	graph.set_sampled(_scene_color_hdr);
	graph.set_storage_write(_final_color_ldr);
}

void FXAAPass::execute(gpukit::CommandBuffer cmd, RenderGraph& graph, const RenderQueue& queue) {
	// Create if not exists
	if (!_fxaa_set) {
		_update_descriptor_set(graph);
	}

	gpukit::Vec2u size = gpukit::image_get_size(graph.get_image(_final_color_ldr)).value();
	gpukit::Vec3u groups = { (size.x + 15) / 16, (size.y + 15) / 16, 1 };

	FXAAPushConstants pc = {};
	pc.inverse_screen_size = gpukit::Vec2f(1.0f / size.x, 1.0f / size.y);
	pc.fixed_threshold = 0.0833f;
	pc.relative_threshold = 0.166f;
	pc.subpixel_quality = 0.75f;

	gpukit::command_bind_compute_pipeline(cmd, _pipeline);
	gpukit::command_bind_uniform_sets(cmd, _shader, 0, _fxaa_set, gpukit::PipelineType::COMPUTE);
	gpukit::command_push_constants(cmd, _shader, 0, sizeof(FXAAPushConstants), &pc);
	gpukit::command_dispatch(cmd, groups.x, groups.y, groups.z);
}

void FXAAPass::on_resize(RenderGraph& graph, const gpukit::Vec2u& size) {
	_update_descriptor_set(graph);
}

void FXAAPass::_update_descriptor_set(RenderGraph& graph) {
	if (_fxaa_set) {
		gpukit::uniform_set_free(_fxaa_set);
	}

	std::vector<gpukit::ShaderUniform> uniforms(2);
	uniforms[0] = { gpukit::ShaderUniformType::SAMPLER_WITH_TEXTURE, 0,
		{ _sampler, graph.get_image(_scene_color_hdr) } };
	uniforms[1] = { gpukit::ShaderUniformType::IMAGE, 1, { graph.get_image(_final_color_ldr) } };

	_fxaa_set = gpukit::uniform_set_create(uniforms, _shader, 0).value();
}

} // namespace glsim
