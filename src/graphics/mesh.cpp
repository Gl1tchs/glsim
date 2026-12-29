#include "graphics/mesh.h"

#include "gpukit/math.h"

namespace glsim {

StaticMesh::~StaticMesh() {
	if (vertex_buffer) {
		gpukit::buffer_free(vertex_buffer);
	}
	if (index_buffer) {
		gpukit::buffer_free(index_buffer);
	}
}

std::shared_ptr<StaticMesh> StaticMesh::create(
		std::span<const MeshVertex> vertices, std::span<const uint32_t> indices) {
	if (vertices.empty() || indices.empty()) {
		return nullptr;
	}

	std::shared_ptr<StaticMesh> smesh = std::make_shared<StaticMesh>();
	smesh->upload(vertices, indices);

	return smesh;
}

static AABB _get_aabb_from_vertices(std::span<const MeshVertex> vertices) {
	gpukit::Vec3f min(std::numeric_limits<float>::max());
	gpukit::Vec3f max(std::numeric_limits<float>::lowest());

	for (const auto& v : vertices) {
		min = gpukit::math::min(min, v.position);
		max = gpukit::math::max(max, v.position);
	}

	return AABB{ min, max };
}

void StaticMesh::upload(std::span<const MeshVertex> vertices, std::span<const uint32_t> indices) {
	const size_t vertex_size = vertices.size() * sizeof(MeshVertex);
	const size_t index_size = indices.size() * sizeof(uint32_t);
	const size_t data_size = vertex_size + index_size;

	gpukit::Buffer staging_buffer = gpukit::buffer_create(
			data_size, gpukit::BUFFER_USAGE_TRANSFER_SRC_BIT, gpukit::MemoryAllocationType::CPU)
											.value();

	uint8_t* mapped_data = gpukit::buffer_map(staging_buffer).value();
	{
		// Copy vertex data
		memcpy(mapped_data, vertices.data(), vertex_size);

		// Copy index data
		memcpy(mapped_data + vertex_size, indices.data(), index_size);
	}
	gpukit::buffer_unmap(staging_buffer);

	// Create vertex buffer
	vertex_buffer = gpukit::buffer_create(vertex_size,
			gpukit::BUFFER_USAGE_STORAGE_BUFFER_BIT |
					gpukit::BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT |
					gpukit::BUFFER_USAGE_TRANSFER_DST_BIT,
			gpukit::MemoryAllocationType::GPU)
							.value();

	// Create index buffer
	index_buffer = gpukit::buffer_create(index_size,
			gpukit::BUFFER_USAGE_INDEX_BUFFER_BIT | gpukit::BUFFER_USAGE_TRANSFER_DST_BIT,
			gpukit::MemoryAllocationType::GPU)
						   .value();

	gpukit::command_immediate_submit([&](gpukit::CommandBuffer cmd) {
		gpukit::BufferCopyRegion region;

		// Copy vertex buffer
		region.src_offset = 0;
		region.size = vertex_size;
		region.dst_offset = 0;

		gpukit::command_copy_buffer(cmd, staging_buffer, vertex_buffer, region);

		// Copy index buffer
		region.src_offset = vertex_size;
		region.size = index_size;
		region.dst_offset = 0;

		gpukit::command_copy_buffer(cmd, staging_buffer, index_buffer, region);
	});

	gpukit::buffer_free(staging_buffer);

	vertex_buffer_address = gpukit::buffer_get_device_address(vertex_buffer).value();
	index_count = static_cast<uint32_t>(indices.size());
	aabb = _get_aabb_from_vertices(vertices);
}

} //namespace glsim
