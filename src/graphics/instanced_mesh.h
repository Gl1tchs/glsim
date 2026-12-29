#pragma once

#include "gpukit/device.h"
#include "gpukit/types.h"

namespace glsim {

/**
 * GPU-backed instanced mesh buffer owning per-instance transform and material
 * storage buffers with device addresses. Accepts flat float32 arrays and packs
 * directly into host-visible GPU buffers in a single pass.
 */
class InstancedMeshData {
public:
	InstancedMeshData() = default;
	~InstancedMeshData();

	InstancedMeshData(const InstancedMeshData&) = delete;
	InstancedMeshData& operator=(const InstancedMeshData&) = delete;

	void set_positions(const float* xyz, uint32_t count);
	void set_transforms(const float* mat4x4_col_major, uint32_t count);
	void set_scales_uniform(float scale);
	void set_scales_per_instance(const float* scales, uint32_t count);
	void set_scales_vec3(const float* xyz, uint32_t count);
	void set_rotations(const float* euler_xyz, uint32_t count);
	void set_colors_rgba(const float* rgba, uint32_t count);
	void set_colors_rgb(const float* rgb, uint32_t count);

	void get_positions(float* out_xyz, uint32_t count) const;

	void reserve(uint32_t capacity);
	void clear();
	void sync_gpu();

	uint32_t count() const { return _count; }
	gpukit::BufferDeviceAddress instance_buffer_address() const { return _instance_buffer.address; }
	gpukit::BufferDeviceAddress material_buffer_address() const { return _material_buffer.address; }

private:
	enum class ScaleMode : uint8_t {
		UNIFORM,
		PER_INSTANCE_SCALAR,
		PER_INSTANCE_VEC3,
	};

	struct DeviceBuffer {
		gpukit::Buffer handle = GL_NULL_HANDLE;
		gpukit::BufferDeviceAddress address = 0;
	};

	void _ensure_capacity(uint32_t count);
	void _ensure_default_materials(uint32_t count);
	void _reallocate_buffer(DeviceBuffer& buffer, uint64_t size);
	void _free_buffer(DeviceBuffer& buffer);
	void _pack_transforms(const float* xyz, uint32_t count);

private:
	uint32_t _count = 0;
	uint32_t _capacity = 0;
	uint32_t _material_initialized_count = 0;

	std::vector<float> _scales;
	std::vector<float> _rotations;
	float _uniform_scale = 1.0f;
	ScaleMode _scale_mode = ScaleMode::UNIFORM;

	bool _instances_dirty = false;
	bool _materials_dirty = false;

	DeviceBuffer _instance_buffer;
	DeviceBuffer _material_buffer;
};

} //namespace glsim
