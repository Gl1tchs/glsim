#include "graphics/graphics_pipeline.h"

#include "graphics/shader_library.h"

namespace glsim {

std::shared_ptr<GraphicsPipeline> GraphicsPipeline::create(const GraphicsPipelineCreateInfo& info) {
	const std::vector<gpukit::SpirvEntry> shader_entries = {
		{
				// Vertex shader
				.byte_code = shader_library::get_spirv_data(info.vertex_shader),
				.stage = gpukit::SHADER_STAGE_VERTEX_BIT,
		},
		{
				// Fragment shader
				.byte_code = shader_library::get_spirv_data(info.fragment_shader),
				.stage = gpukit::SHADER_STAGE_FRAGMENT_BIT,
		},
	};

	auto shader_res = gpukit::shader_create(shader_entries);
	if (shader_res.is_error()) {
		return nullptr;
	}

	const gpukit::GraphicsPipelineCreateInfo create_info = {
		.shader = shader_res.value(),
		.primitive = info.primitive,
		.vertex_input_state = {},
		.rasterization_state = {
			.wireframe = info.wireframe,
		},
		.multisample_state = {},
		.depth_stencil_state = {
			.enable_depth_test = info.enable_depth_testing,
			.enable_depth_write = info.enable_depth_write,
			.depth_compare_operator = gpukit::CompareOperator::LESS,
			.enable_depth_range = true,
		},
		.color_blend_state = info.enable_blend
				? gpukit::PipelineColorBlendState::create_blend(
						  static_cast<int>(info.color_attachments.size()))
				: gpukit::PipelineColorBlendState::create_disabled(
						  static_cast<int>(info.color_attachments.size())),
		.dynamic_state = 0,
		.render_pass = GL_NULL_HANDLE,
		.rendering_info = {
			.color_attachments = info.color_attachments,
			.depth_attachment = info.depth_attachment,
		},
	};

	auto pipeline_res = gpukit::graphics_pipeline_create(create_info);
	if (pipeline_res.is_error()) {
		gpukit::shader_free(shader_res.value());
		return nullptr;
	}

	std::shared_ptr<GraphicsPipeline> gp = std::make_shared<GraphicsPipeline>();
	gp->pipeline = pipeline_res.value();
	gp->shader = shader_res.value();

	return gp;
}

GraphicsPipeline::~GraphicsPipeline() {
	if (pipeline) {
		gpukit::pipeline_free(pipeline);
	}
	if (shader) {
		gpukit::shader_free(shader);
	}
}

} //namespace glsim
