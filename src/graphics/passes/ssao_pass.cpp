#include "graphics/passes/ssao_pass.h"

#include "core/random.h"
#include "gpukit/types.h"
#include "graphics/render_graph.h"
#include "graphics/shader_library.h"

namespace glsim {

struct SSAOData {
	gpukit::Mat4 viewproj;
	float radius;
	float bias;
	float _padding[2];
	gpukit::Vec4f samples[64];
};

SSAOPass::SSAOPass() {
	_nearest_sampler = gpukit::sampler_create({
													  .min_filter = gpukit::ImageFiltering::NEAREST,
													  .mag_filter = gpukit::ImageFiltering::NEAREST,
											  })
							   .value();

	_create_pipelines();

	// Init SSAO Kernel Buffer
	_ssao_params_buffer = gpukit::buffer_create(sizeof(SSAOData),
			gpukit::BUFFER_USAGE_UNIFORM_BUFFER_BIT | gpukit::BUFFER_USAGE_TRANSFER_DST_BIT,
			gpukit::MemoryAllocationType::CPU)
								  .value();

	// Populate static kernel data
	SSAOData* data = reinterpret_cast<SSAOData*>(gpukit::buffer_map(_ssao_params_buffer).value());
	if (data) {
		data->radius = 0.6f;
		data->bias = 0.001f;
		for (int i = 0; i < 64; ++i) {
			gpukit::Vec3f sample(
					random_float(-1.0f, 1.0f), random_float(-1.0f, 1.0f), random_float(0.0f, 1.0f));
			sample = sample.normalize();
			float scale = static_cast<float>(i) / 64.0f;
			scale = 0.1f + (scale * scale) * 0.9f;
			const gpukit::Vec3f scaled = sample * scale;
			data->samples[i] = gpukit::Vec4f(scaled.x, scaled.y, scaled.z, 0.0f);
		}
		gpukit::buffer_unmap(_ssao_params_buffer);
	}
}

SSAOPass::~SSAOPass() {
	if (_blur_set) {
		gpukit::uniform_set_free(_blur_set);
	}
	gpukit::pipeline_free(_blur_pipeline);
	gpukit::shader_free(_blur_shader);

	gpukit::buffer_free(_ssao_params_buffer);
	gpukit::sampler_free(_nearest_sampler);
	if (_ssao_set) {
		gpukit::uniform_set_free(_ssao_set);
	}
	gpukit::pipeline_free(_ssao_pipeline);
	gpukit::shader_free(_ssao_shader);
}

void SSAOPass::setup(RenderGraph& graph) {
	// Acquire Inputs
	_g_position = graph.declare_image("GBuffer_Position");
	_g_normal = graph.declare_image("GBuffer_Normal");

	// Create Outputs
	_ssao_raw = graph.declare_image("SSAO_Raw", { gpukit::DataFormat::R8_UNORM });
	_ssao_blur = graph.declare_image("SSAO_Blur", { gpukit::DataFormat::R8_UNORM });

	// Define Usage
	graph.set_sampled(_g_position);
	graph.set_sampled(_g_normal);

	graph.set_storage_write(_ssao_raw);
	graph.set_storage_write(_ssao_blur);
}

void SSAOPass::execute(gpukit::CommandBuffer cmd, RenderGraph& graph, const RenderQueue& queue) {
	// Update SSAO data
	{
		SSAOData* data =
				reinterpret_cast<SSAOData*>(gpukit::buffer_map(_ssao_params_buffer).value());
		if (data) {
			data->viewproj = queue.viewproj;
			gpukit::buffer_unmap(_ssao_params_buffer);
		}
	}

	// Ensure descriptors are valid (create if first run)
	if (!_ssao_set) {
		_update_descriptor_sets(graph);
	}

	gpukit::Image raw_img = graph.get_image(_ssao_raw);
	gpukit::Vec2u size = gpukit::image_get_size(raw_img).value();
	gpukit::Vec3u groups = { (size.x + 15) / 16, (size.y + 15) / 16, 1 };

	// Dispatch SSAO Calculation
	gpukit::command_bind_compute_pipeline(cmd, _ssao_pipeline);
	gpukit::command_bind_uniform_sets(
			cmd, _ssao_shader, 0, _ssao_set, gpukit::PipelineType::COMPUTE);
	gpukit::command_dispatch(cmd, groups.x, groups.y, groups.z);

	// Barrier between SSAO_calc and SSAO_blur
	graph.transition_image(cmd, _ssao_raw, gpukit::ImageLayout::SHADER_READ_ONLY_OPTIMAL);

	// Dispatch Blur
	gpukit::command_bind_compute_pipeline(cmd, _blur_pipeline);
	gpukit::command_bind_uniform_sets(
			cmd, _blur_shader, 0, _blur_set, gpukit::PipelineType::COMPUTE);
	gpukit::command_dispatch(cmd, groups.x, groups.y, groups.z);
}

void SSAOPass::on_resize(RenderGraph& graph, const gpukit::Vec2u& size) {
	// Physical images changed, we must recreate descriptors pointing to them
	_update_descriptor_sets(graph);
}

void SSAOPass::_update_descriptor_sets(RenderGraph& graph) {
	if (_ssao_set) {
		gpukit::uniform_set_free(_ssao_set);
	}
	if (_blur_set) {
		gpukit::uniform_set_free(_blur_set);
	}

	gpukit::Image phys_pos = graph.get_image(_g_position);
	gpukit::Image phys_norm = graph.get_image(_g_normal);
	gpukit::Image phys_raw = graph.get_image(_ssao_raw);
	gpukit::Image phys_blur = graph.get_image(_ssao_blur);

	// Set 1: Calc
	{
		std::vector<gpukit::ShaderUniform> uniforms(4);
		uniforms[0] = { gpukit::ShaderUniformType::UNIFORM_BUFFER, 0, { _ssao_params_buffer } };
		uniforms[1] = { gpukit::ShaderUniformType::SAMPLER_WITH_TEXTURE, 1,
			{ _nearest_sampler, phys_pos } };
		uniforms[2] = { gpukit::ShaderUniformType::SAMPLER_WITH_TEXTURE, 2,
			{ _nearest_sampler, phys_norm } };
		uniforms[3] = { gpukit::ShaderUniformType::IMAGE, 3, { phys_raw } };

		_ssao_set = gpukit::uniform_set_create(uniforms, _ssao_shader, 0).value();
	}

	// Set 2: Blur (samples SSAO_Raw, writes SSAO_Blur)
	{
		std::vector<gpukit::ShaderUniform> uniforms(2);
		uniforms[0] = { gpukit::ShaderUniformType::SAMPLER_WITH_TEXTURE, 0,
			{ _nearest_sampler, phys_raw } };
		uniforms[1] = { gpukit::ShaderUniformType::IMAGE, 1, { phys_blur } };

		_blur_set = gpukit::uniform_set_create(uniforms, _blur_shader, 0).value();
	}
}

void SSAOPass::_create_pipelines() {
	gpukit::SpirvEntry ssao_entry = {
		.byte_code = shader_library::get_spirv_data("ssao/ssao_calc.comp.spv"),
		.stage = gpukit::SHADER_STAGE_COMPUTE_BIT,
	};
	_ssao_shader = gpukit::shader_create(ssao_entry).value();
	_ssao_pipeline = gpukit::compute_pipeline_create(_ssao_shader).value();

	gpukit::SpirvEntry blur_entry = {
		.byte_code = shader_library::get_spirv_data("ssao/ssao_blur.comp.spv"),
		.stage = gpukit::SHADER_STAGE_COMPUTE_BIT,
	};
	_blur_shader = gpukit::shader_create(blur_entry).value();
	_blur_pipeline = gpukit::compute_pipeline_create(_blur_shader).value();
}

} // namespace glsim
