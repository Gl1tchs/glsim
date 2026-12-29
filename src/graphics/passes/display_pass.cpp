#include "graphics/passes/display_pass.h"

#include "gpukit/types.h"
#include "graphics/render_graph.h"

namespace glsim {

DisplayPass::DisplayPass(gpukit::DataFormat backbuffer_format) {
	// Create Sampler
	_sampler = gpukit::sampler_create({ .min_filter = gpukit::ImageFiltering::NEAREST,
											  .mag_filter = gpukit::ImageFiltering::NEAREST })
					   .value();

	// Create Pipeline
	const GraphicsPipelineCreateInfo create_info = {
		.color_attachments = { backbuffer_format },
		.enable_depth_testing = false,
		.vertex_shader = "display/fullscreen.vert.spv",
		.fragment_shader = "display/blit_cc.frag.spv",
	};
	_pipeline = GraphicsPipeline::create(create_info);
}

DisplayPass::~DisplayPass() {
	if (_display_set) {
		gpukit::uniform_set_free(_display_set);
	}
	gpukit::sampler_free(_sampler);
}

void DisplayPass::setup(RenderGraph& graph) {
	// Inputs
	_final_color_ldr = graph.declare_image("Final_Color_LDR");

	// Output
	// RenderingSystem imports the physical image every frame before compile.
	_backbuffer = graph.declare_image("Backbuffer");

	// Usage
	graph.set_sampled(_final_color_ldr);
	graph.set_render_target(_backbuffer);
}

void DisplayPass::execute(gpukit::CommandBuffer cmd, RenderGraph& graph, const RenderQueue& queue) {
	// Create if not exists
	if (!_display_set) {
		_update_descriptor_set(graph);
	}

	gpukit::Image target = graph.get_image(_backbuffer);

	gpukit::RenderingAttachment attachment = {};
	attachment.image = target;
	attachment.load_op = gpukit::AttachmentLoadOp::CLEAR;
	attachment.store_op = gpukit::AttachmentStoreOp::STORE;
	attachment.clear_color = queue.clear_color;

	gpukit::Vec2u target_size = gpukit::image_get_size(target).value();

	gpukit::command_begin_rendering(cmd, target_size, attachment);
	{
		gpukit::command_bind_graphics_pipeline(cmd, _pipeline->pipeline);
		gpukit::command_bind_uniform_sets(cmd, _pipeline->shader, 0, _display_set);
		gpukit::command_draw(cmd, 6);
	}
	gpukit::command_end_rendering(cmd);
}

void DisplayPass::on_resize(RenderGraph& graph, const gpukit::Vec2u& size) {
	_update_descriptor_set(graph);
}

void DisplayPass::_update_descriptor_set(RenderGraph& graph) {
	if (_display_set) {
		gpukit::uniform_set_free(_display_set);
	}

	std::vector<gpukit::ShaderUniform> uniforms(1);
	uniforms[0] = { gpukit::ShaderUniformType::SAMPLER_WITH_TEXTURE, 0,
		{ _sampler, graph.get_image(_final_color_ldr) } };

	_display_set = gpukit::uniform_set_create(uniforms, _pipeline->shader, 0).value();
}

} // namespace glsim
