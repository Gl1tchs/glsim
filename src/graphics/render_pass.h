#pragma once

#include "core/components.h"
#include "gpukit/matrix.h"
#include "gpukit/types.h"
#include "graphics/mesh.h"
#include "graphics/texture.h"

namespace glsim {

struct QueueInstance {
	gpukit::Mat4 transform;
	uint32_t material_index = 0;
};

struct QueueBatch {
	std::shared_ptr<StaticMesh> mesh;
	std::vector<QueueInstance> instances;
};

struct GpuBatch {
	std::shared_ptr<StaticMesh> mesh;
	gpukit::BufferDeviceAddress instance_buffer_addr = 0;
	gpukit::BufferDeviceAddress material_buffer_addr = 0;
	uint32_t instance_count = 0;
};

struct QueueMaterial {
	gpukit::Color base_color = gpukit::COLOR_WHITE;
	std::shared_ptr<Texture> albedo_map = nullptr;
};

struct QueueLight {
	LightType type = LightType::DIRECTIONAL;
	gpukit::Vec3f position = gpukit::Vec3f::zero();
	gpukit::Vec3f direction = gpukit::Vec3f(0.5f, 1.0f, 0.5f);
	gpukit::Color color = gpukit::COLOR_WHITE;
	float intensity = 1.0f;
	float range = 25.0f;
};

struct QueueFieldPlane {
	gpukit::Mat4 transform;
	gpukit::BufferDeviceAddress field_buffer_addr = 0;
	gpukit::BufferDeviceAddress overlay_buffer_addr = 0;
	uint32_t width = 0;
	uint32_t height = 0;
	Colormap colormap = Colormap::RDBU;
	bool has_overlay = false;
	float vmin = -1.0f;
	float vmax = 1.0f;
	float opacity = 1.0f;
	bool additive = false;
	float overlay_threshold = 0.5f;
	gpukit::Color overlay_color = gpukit::Color(1.0f, 1.0f, 1.0f, 0.35f);
};

struct QueueLineBatch {
	gpukit::Mat4 transform;
	gpukit::BufferDeviceAddress vertex_buffer_addr = 0;
	uint32_t vertex_count = 0;
	bool additive = false;
};

struct RenderQueue {
	// Scene Globals
	gpukit::Mat4 viewproj;
	gpukit::Vec3f camera_pos;

	// Settings
	gpukit::Color clear_color;
	gpukit::Color ambient_color = gpukit::Color(0.2f, 0.2f, 0.2f, 1.0f);

	// Drawing Lists
	std::vector<QueueBatch> opaque_batches;
	std::vector<GpuBatch> gpu_batches;
	std::vector<QueueFieldPlane> field_planes;
	std::vector<QueueLineBatch> line_batches;

	// Resources to upload
	std::vector<QueueMaterial> materials;
	std::shared_ptr<Texture> default_texture = nullptr;

	// Scene lights
	std::vector<QueueLight> lights;
};

class RenderGraph;

class IRenderPass {
public:
	virtual ~IRenderPass() = default;

	virtual void setup(RenderGraph& graph) = 0;
	virtual void execute(
			gpukit::CommandBuffer cmd, RenderGraph& graph, const RenderQueue& queue) = 0;

	virtual void on_resize(RenderGraph& graph, const gpukit::Vec2u& size) {}
};

} //namespace glsim
