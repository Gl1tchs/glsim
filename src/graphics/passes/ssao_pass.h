#pragma once

#include "graphics/render_graph.h"
#include "graphics/render_pass.h"

namespace glsim {

/**
 * Compute Pass responsible for rendering SSAO Buffer
 */
class SSAOPass : public IRenderPass {
public:
	SSAOPass();
	virtual ~SSAOPass();

	void setup(RenderGraph& graph) override;

	void execute(gpukit::CommandBuffer cmd, RenderGraph& graph, const RenderQueue& queue) override;

	void on_resize(RenderGraph& graph, const gpukit::Vec2u& size) override;

private:
	void _create_pipelines();
	void _update_descriptor_sets(RenderGraph& graph);

private:
	VImageHandle _g_position = 0;
	VImageHandle _g_normal = 0;
	VImageHandle _ssao_raw = 0;
	VImageHandle _ssao_blur = 0;

	// Calculation pipeline
	gpukit::Pipeline _ssao_pipeline = GL_NULL_HANDLE;
	gpukit::Shader _ssao_shader = GL_NULL_HANDLE;
	gpukit::UniformSet _ssao_set = GL_NULL_HANDLE;

	gpukit::Buffer _ssao_params_buffer = GL_NULL_HANDLE;

	// Blur pipeline
	gpukit::Pipeline _blur_pipeline = GL_NULL_HANDLE;
	gpukit::Shader _blur_shader = GL_NULL_HANDLE;
	gpukit::UniformSet _blur_set = GL_NULL_HANDLE;

	gpukit::Sampler _nearest_sampler = GL_NULL_HANDLE;
};

} //namespace glsim
