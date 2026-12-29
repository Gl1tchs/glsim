#pragma once

#include "gpukit/device.h"
#include "gpukit/types.h"

#include <span>

namespace glsim {

/**
 * GPU-backed instanced mesh buffer owning per-instance transform and material
 * storage buffers with device addresses. Accepts flat float32 spans and packs
 * directly into host-visible GPU buffers in a single pass.
 */
class InstancedMeshData {
public:
	InstancedMeshData() = default;
	~InstancedMeshData();

	InstancedMeshData(const InstancedMeshData&) = delete;
	InstancedMeshData& operator=(const InstancedMeshData&) = delete;

	void set_positions(std::span<const float> p_xyz);
	void set_transforms(std::span<const float> p_mat4x4_col_major);
	void set_scales_uniform(float p_scale);
	void set_scales_per_instance(std::span<const float> p_scales);
	void set_scales_vec3(std::span<const float> p_xyz);
	void set_rotations(std::span<const float> p_euler_xyz);
	void set_directions(std::span<const float> p_dir_xyz);
	void set_colors_rgba(std::span<const float> p_rgba);
	void set_colors_rgb(std::span<const float> p_rgb);

	void get_positions(std::span<float> p_out_xyz) const;

	void reserve(uint32_t p_capacity);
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

	void _ensure_capacity(uint32_t p_count);
	void _ensure_default_materials(uint32_t p_count);
	void _reallocate_buffer(DeviceBuffer& p_buffer, uint64_t p_size);
	void _free_buffer(DeviceBuffer& p_buffer);
	void _pack_transforms(std::span<const float> p_xyz);

private:
	uint32_t _count = 0;
	uint32_t _capacity = 0;
	uint32_t _material_initialized_count = 0;

	std::vector<float> _scales;
	std::vector<float> _rotations;
	std::vector<float> _directions;
	float _uniform_scale = 1.0f;
	ScaleMode _scale_mode = ScaleMode::UNIFORM;

	bool _instances_dirty = false;
	bool _materials_dirty = false;

	DeviceBuffer _instance_buffer;
	DeviceBuffer _material_buffer;
};

} //namespace glsim
