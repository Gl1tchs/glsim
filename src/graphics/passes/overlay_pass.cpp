#include "graphics/passes/overlay_pass.h"

#include "gpukit/types.h"
#include "graphics/render_graph.h"

namespace glsim {

struct FieldPushConstants {
	gpukit::Mat4 mvp;
	gpukit::BufferDeviceAddress field_addr = 0;
	gpukit::BufferDeviceAddress overlay_addr = 0;
	uint32_t width = 0;
	uint32_t height = 0;
	uint32_t colormap = 0;
	uint32_t has_overlay = 0;
	float vmin = -1.0f;
	float vmax = 1.0f;
	float opacity = 1.0f;
	float overlay_threshold = 0.5f;
	gpukit::Vec4f overlay_color;
};

struct LinePushConstants {
	gpukit::Mat4 mvp;
	gpukit::BufferDeviceAddress vertex_addr = 0;
};

OverlayPass::OverlayPass() {
	auto make_field_pipeline = [](BlendMode blend) {
		const GraphicsPipelineCreateInfo info = {
			.color_attachments = { gpukit::DataFormat::R16G16B16A16_SFLOAT },
			.depth_attachment = gpukit::DataFormat::D32_SFLOAT,
			.primitive = gpukit::RenderPrimitive::TRIANGLE_LIST,
			.blend_mode = blend,
			.enable_depth_testing = true,
			.enable_depth_write = false,
			.vertex_shader = "overlay/field_plane.vert.spv",
			.fragment_shader = "overlay/field_plane.frag.spv",
		};
		return GraphicsPipeline::create(info);
	};

	auto make_line_pipeline = [](BlendMode blend) {
		const GraphicsPipelineCreateInfo info = {
			.color_attachments = { gpukit::DataFormat::R16G16B16A16_SFLOAT },
			.depth_attachment = gpukit::DataFormat::D32_SFLOAT,
			.primitive = gpukit::RenderPrimitive::LINE_LIST,
			.blend_mode = blend,
			.enable_depth_testing = true,
			.enable_depth_write = false,
			.vertex_shader = "overlay/line_batch.vert.spv",
			.fragment_shader = "overlay/line_batch.frag.spv",
		};
		return GraphicsPipeline::create(info);
	};

	_field_alpha_pipeline = make_field_pipeline(BlendMode::ALPHA);
	_field_additive_pipeline = make_field_pipeline(BlendMode::ADDITIVE);
	_line_alpha_pipeline = make_line_pipeline(BlendMode::ALPHA);
	_line_additive_pipeline = make_line_pipeline(BlendMode::ADDITIVE);
}

void OverlayPass::setup(RenderGraph& graph) {
	_scene_color_hdr = graph.declare_image("Scene_Color_HDR");
	_g_depth = graph.declare_image("GBuffer_Depth");

	graph.set_render_target(_scene_color_hdr);
	graph.set_render_target(_g_depth);
}

void OverlayPass::execute(gpukit::CommandBuffer cmd, RenderGraph& graph, const RenderQueue& queue) {
	if (queue.field_planes.empty() && queue.line_batches.empty()) {
		return;
	}

	gpukit::Image target = graph.get_image(_scene_color_hdr);
	gpukit::Image depth = graph.get_image(_g_depth);

	gpukit::RenderingAttachment color_att = {};
	color_att.image = target;
	color_att.load_op = gpukit::AttachmentLoadOp::LOAD;
	color_att.store_op = gpukit::AttachmentStoreOp::STORE;

	const gpukit::Vec2u target_size = gpukit::image_get_size(target).value();

	gpukit::command_begin_rendering(cmd, target_size, color_att, depth);
	{
		for (const auto& fp : queue.field_planes) {
			const auto& pipe = fp.additive ? _field_additive_pipeline : _field_alpha_pipeline;
			gpukit::command_bind_graphics_pipeline(cmd, pipe->pipeline);

			FieldPushConstants pc = {};
			pc.mvp = queue.viewproj * fp.transform;
			pc.field_addr = fp.field_buffer_addr;
			pc.overlay_addr = fp.overlay_buffer_addr;
			pc.width = fp.width;
			pc.height = fp.height;
			pc.colormap = static_cast<uint32_t>(fp.colormap);
			pc.has_overlay = fp.has_overlay ? 1u : 0u;
			pc.vmin = fp.vmin;
			pc.vmax = fp.vmax;
			pc.opacity = fp.opacity;
			pc.overlay_threshold = fp.overlay_threshold;
			pc.overlay_color = gpukit::Vec4f(
					fp.overlay_color.r, fp.overlay_color.g, fp.overlay_color.b, fp.overlay_color.a);

			gpukit::command_push_constants(cmd, pipe->shader, 0, sizeof(FieldPushConstants), &pc);
			gpukit::command_draw(cmd, 6);
		}

		for (const auto& lb : queue.line_batches) {
			const auto& pipe = lb.additive ? _line_additive_pipeline : _line_alpha_pipeline;
			gpukit::command_bind_graphics_pipeline(cmd, pipe->pipeline);

			LinePushConstants pc = {};
			pc.mvp = queue.viewproj * lb.transform;
			pc.vertex_addr = lb.vertex_buffer_addr;

			gpukit::command_push_constants(cmd, pipe->shader, 0, sizeof(LinePushConstants), &pc);
			gpukit::command_draw(cmd, lb.vertex_count);
		}
	}
	gpukit::command_end_rendering(cmd);
}

} //namespace glsim
