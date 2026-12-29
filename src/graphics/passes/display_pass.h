#pragma once

#include "graphics/graphics_pipeline.h"
#include "graphics/render_graph.h"
#include "graphics/render_pass.h"

namespace glsim {

class DisplayPass : public IRenderPass {
public:
	DisplayPass(gpukit::DataFormat backbuffer_format);
	virtual ~DisplayPass();

	void setup(RenderGraph& graph) override;
	void execute(gpukit::CommandBuffer cmd, RenderGraph& graph, const RenderQueue& queue) override;

	void on_resize(RenderGraph& graph, const gpukit::Vec2u& size) override;

private:
	void _update_descriptor_set(RenderGraph& graph);

private:
	VImageHandle _final_color_ldr = 0;
	VImageHandle _backbuffer = 0;

	std::shared_ptr<GraphicsPipeline> _pipeline;
	gpukit::Sampler _sampler = GL_NULL_HANDLE;
	gpukit::UniformSet _display_set = GL_NULL_HANDLE;
};

} //namespace glsim
