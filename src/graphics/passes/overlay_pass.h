#pragma once

#include "graphics/graphics_pipeline.h"
#include "graphics/render_graph.h"
#include "graphics/render_pass.h"

namespace glsim {

/**
 * Forward emissive/transparent overlay pass running after LightingPass and
 * before FXAAPass. Renders 2D FieldPlaneComponent grids and LineBatchComponent
 * primitives with depth testing against GBuffer_Depth and alpha or additive blending.
 */
class OverlayPass : public IRenderPass {
public:
	OverlayPass();
	~OverlayPass() override = default;

	void setup(RenderGraph& graph) override;
	void execute(gpukit::CommandBuffer cmd, RenderGraph& graph, const RenderQueue& queue) override;

private:
	VImageHandle _scene_color_hdr = 0;
	VImageHandle _g_depth = 0;

	std::shared_ptr<GraphicsPipeline> _field_alpha_pipeline;
	std::shared_ptr<GraphicsPipeline> _field_additive_pipeline;
	std::shared_ptr<GraphicsPipeline> _line_alpha_pipeline;
	std::shared_ptr<GraphicsPipeline> _line_additive_pipeline;
};

} //namespace glsim
