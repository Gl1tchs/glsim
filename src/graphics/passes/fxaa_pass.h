#pragma once

#include "graphics/render_graph.h"
#include "graphics/render_pass.h"

namespace glsim {

class FXAAPass : public IRenderPass {
public:
	FXAAPass();
	virtual ~FXAAPass();

	void setup(RenderGraph& graph) override;
	void execute(gpukit::CommandBuffer cmd, RenderGraph& graph, const RenderQueue& queue) override;

	void on_resize(RenderGraph& graph, const gpukit::Vec2u& size) override;

private:
	void _update_descriptor_set(RenderGraph& graph);

private:
	VImageHandle _scene_color_hdr = 0;
	VImageHandle _final_color_ldr = 0;

	gpukit::Pipeline _pipeline = GL_NULL_HANDLE;
	gpukit::Shader _shader = GL_NULL_HANDLE;
	gpukit::Sampler _sampler = GL_NULL_HANDLE;
	gpukit::UniformSet _fxaa_set = GL_NULL_HANDLE;
};

} //namespace glsim
