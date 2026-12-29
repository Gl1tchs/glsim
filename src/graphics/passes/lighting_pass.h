#pragma once

#include "graphics/graphics_pipeline.h"
#include "graphics/render_graph.h"
#include "graphics/render_pass.h"

namespace glsim {

/**
 * Deferred Lighting Pass
 * Renders full screen quad, combining G-Buffers + SSAO + dynamic scene lights
 */
class LightingPass : public IRenderPass {
public:
	static constexpr uint32_t MAX_LIGHTS = 32;

	LightingPass();
	virtual ~LightingPass();

	void setup(RenderGraph& graph) override;
	void execute(gpukit::CommandBuffer cmd, RenderGraph& graph, const RenderQueue& queue) override;

	void on_resize(RenderGraph& graph, const gpukit::Vec2u& size) override;

private:
	void _update_descriptor_set(RenderGraph& graph);

private:
	VImageHandle _g_position = 0;
	VImageHandle _g_albedo = 0;
	VImageHandle _g_normal = 0;
	VImageHandle _g_ssao = 0;
	VImageHandle _scene_color_hdr = 0;

	std::shared_ptr<GraphicsPipeline> _pipeline;
	gpukit::Sampler _sampler = GL_NULL_HANDLE;
	gpukit::Buffer _lights_buffer = GL_NULL_HANDLE;
	gpukit::UniformSet _lighting_set = GL_NULL_HANDLE;
};

} //namespace glsim
