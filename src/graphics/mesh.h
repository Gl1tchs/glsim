#pragma once

#include "gpukit/device.h"
#include "gpukit/types.h"
#include "gpukit/vector.h"
#include "graphics/aabb.h"

namespace glsim {

struct MeshVertex {
	gpukit::Vec3f position;
	float uv_x;
	gpukit::Vec3f normal;
	float uv_y;
};

struct StaticMesh {
	gpukit::Buffer vertex_buffer = GL_NULL_HANDLE;
	gpukit::Buffer index_buffer = GL_NULL_HANDLE;
	gpukit::BufferDeviceAddress vertex_buffer_address = 0;
	uint32_t index_count = 0;

	AABB aabb;

	virtual ~StaticMesh();

	static std::shared_ptr<StaticMesh> create(
			std::span<const MeshVertex> vertices, std::span<const uint32_t> indices);

	void upload(std::span<const MeshVertex> vertices, std::span<const uint32_t> indices);
};

} //namespace glsim
