#pragma once

#include "graphics/graphics_pipeline.h"
#include "graphics/render_graph.h"
#include "graphics/render_pass.h"

namespace glsim {

/**
 * Deferred Pass responsible for rendering G-Buffers
 */
class GeometryPass : public IRenderPass {
public:
	GeometryPass();
	virtual ~GeometryPass();

	void setup(RenderGraph& graph) override;
	void execute(gpukit::CommandBuffer cmd, RenderGraph& graph, const RenderQueue& queue) override;

private:
	std::shared_ptr<GraphicsPipeline> _pipeline;

	// Graph Handles
	VImageHandle _g_position = 0;
	VImageHandle _g_normal = 0;
	VImageHandle _g_albedo = 0;
	VImageHandle _g_depth = 0;

	// GPU Resources
	gpukit::Buffer _scene_buffer = GL_NULL_HANDLE;
	gpukit::BufferDeviceAddress _scene_buffer_addr = 0;

	gpukit::Buffer _instance_buffer = GL_NULL_HANDLE;
	gpukit::BufferDeviceAddress _instance_buffer_addr = 0;

	gpukit::Buffer _material_buffer = GL_NULL_HANDLE;
	gpukit::BufferDeviceAddress _material_buffer_addr = 0;

	gpukit::UniformSet _bindless_textures = GL_NULL_HANDLE;
};

} //namespace glsim
