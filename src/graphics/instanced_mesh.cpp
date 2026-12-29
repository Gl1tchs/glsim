#include "graphics/instanced_mesh.h"

#include "gpukit/color.h"
#include "gpukit/matrix.h"
#include "gpukit/vector.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace glsim {

namespace {

constexpr uint32_t MIN_BUFFER_CAPACITY = 64;

struct GpuInstanceData {
	gpukit::Mat4 transform;
	uint32_t material_id = 0;
	uint32_t _padding[3] = {};
};

struct GpuMaterialData {
	gpukit::Color base_color = gpukit::COLOR_WHITE;
	uint32_t diffuse_tex_id = 0;
	uint32_t _padding[3] = {};
};

template <typename T> class ScopedBufferMap {
public:
	explicit ScopedBufferMap(gpukit::Buffer p_buffer) :
			_buffer(p_buffer), _ptr(reinterpret_cast<T*>(gpukit::buffer_map(p_buffer).value())) {}

	~ScopedBufferMap() {
		if (_buffer != GL_NULL_HANDLE) {
			gpukit::buffer_unmap(_buffer);
		}
	}

	ScopedBufferMap(const ScopedBufferMap&) = delete;
	ScopedBufferMap& operator=(const ScopedBufferMap&) = delete;

	T* data() { return _ptr; }
	T& operator[](size_t p_index) { return _ptr[p_index]; }

private:
	gpukit::Buffer _buffer = GL_NULL_HANDLE;
	T* _ptr = nullptr;
};

} //namespace

InstancedMeshData::~InstancedMeshData() {
	_free_buffer(_instance_buffer);
	_free_buffer(_material_buffer);
}

void InstancedMeshData::_free_buffer(DeviceBuffer& p_buffer) {
	if (p_buffer.handle != GL_NULL_HANDLE) {
		gpukit::buffer_free(p_buffer.handle);
		p_buffer.handle = GL_NULL_HANDLE;
		p_buffer.address = 0;
	}
}

void InstancedMeshData::_reallocate_buffer(DeviceBuffer& p_buffer, uint64_t p_size) {
	_free_buffer(p_buffer);

	constexpr gpukit::BufferUsageFlags usage = gpukit::BUFFER_USAGE_STORAGE_BUFFER_BIT |
			gpukit::BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
	p_buffer.handle =
			gpukit::buffer_create(p_size, usage, gpukit::MemoryAllocationType::CPU).value();
	p_buffer.address = gpukit::buffer_get_device_address(p_buffer.handle).value();
}

void InstancedMeshData::_ensure_capacity(uint32_t p_count) {
	if (p_count <= _capacity) {
		return;
	}

	const uint32_t new_cap = std::max(p_count, std::max(_capacity * 2, MIN_BUFFER_CAPACITY));
	if (_instance_buffer.handle != GL_NULL_HANDLE || _material_buffer.handle != GL_NULL_HANDLE) {
		gpukit::device_wait();
	}

	_reallocate_buffer(_instance_buffer, sizeof(GpuInstanceData) * new_cap);
	_reallocate_buffer(_material_buffer, sizeof(GpuMaterialData) * new_cap);

	_capacity = new_cap;
	_material_initialized_count = 0;
}

void InstancedMeshData::_ensure_default_materials(uint32_t p_count) {
	if (_material_initialized_count >= p_count) {
		return;
	}

	ScopedBufferMap<GpuMaterialData> dst(_material_buffer.handle);
	for (uint32_t i = _material_initialized_count; i < p_count; ++i) {
		dst[i].base_color = gpukit::COLOR_WHITE;
		dst[i].diffuse_tex_id = 0;
	}

	_material_initialized_count = p_count;
	_materials_dirty = true;
}

void InstancedMeshData::_pack_transforms(std::span<const float> p_xyz) {
	const uint32_t count = static_cast<uint32_t>(p_xyz.size() / 3);
	_ensure_capacity(count);
	_ensure_default_materials(count);

	ScopedBufferMap<GpuInstanceData> dst(_instance_buffer.handle);
	const bool has_dir = (_directions.size() >= static_cast<size_t>(count) * 3);
	const bool has_rot = !has_dir && (_rotations.size() >= static_cast<size_t>(count) * 3);

	for (uint32_t i = 0; i < count; ++i) {
		const size_t base = static_cast<size_t>(i) * 3;
		const float px = p_xyz[base + 0];
		const float py = p_xyz[base + 1];
		const float pz = p_xyz[base + 2];

		float sx = _uniform_scale;
		float sy = _uniform_scale;
		float sz = _uniform_scale;
		if (_scale_mode == ScaleMode::PER_INSTANCE_SCALAR && i < _scales.size()) {
			sx = sy = sz = _scales[i];
		} else if (_scale_mode == ScaleMode::PER_INSTANCE_VEC3 && (base + 2) < _scales.size()) {
			sx = _scales[base + 0];
			sy = _scales[base + 1];
			sz = _scales[base + 2];
		}

		if (has_dir) {
			gpukit::Vec3f up(_directions[base + 0], _directions[base + 1], _directions[base + 2]);
			const float len = up.length();
			if (len > 1e-6f) {
				up = up / len;
			} else {
				up = gpukit::Vec3f(0.0f, 1.0f, 0.0f);
			}

			const gpukit::Vec3f ref = (std::abs(up.y) < 0.99f) ? gpukit::Vec3f(0.0f, 1.0f, 0.0f)
															   : gpukit::Vec3f(1.0f, 0.0f, 0.0f);
			const gpukit::Vec3f right = ref.cross(up).normalize();
			const gpukit::Vec3f forward = up.cross(right).normalize();

			gpukit::Mat4& m = dst[i].transform;
			m[0] = gpukit::Vec4f(right.x * sx, right.y * sx, right.z * sx, 0.0f);
			m[1] = gpukit::Vec4f(up.x * sy, up.y * sy, up.z * sy, 0.0f);
			m[2] = gpukit::Vec4f(forward.x * sz, forward.y * sz, forward.z * sz, 0.0f);
			m[3] = gpukit::Vec4f(px, py, pz, 1.0f);
		} else if (!has_rot) {
			gpukit::Mat4& m = dst[i].transform;
			m[0] = gpukit::Vec4f(sx, 0.0f, 0.0f, 0.0f);
			m[1] = gpukit::Vec4f(0.0f, sy, 0.0f, 0.0f);
			m[2] = gpukit::Vec4f(0.0f, 0.0f, sz, 0.0f);
			m[3] = gpukit::Vec4f(px, py, pz, 1.0f);
		} else {
			const gpukit::Vec3f pos(px, py, pz);
			const gpukit::Vec3f rot(
					_rotations[base + 0], _rotations[base + 1], _rotations[base + 2]);
			const gpukit::Vec3f scl(sx, sy, sz);
			dst[i].transform = gpukit::Mat4::translate(pos) * gpukit::Mat4::from_euler_angles(rot) *
					gpukit::Mat4::scale(scl);
		}

		dst[i].material_id = i;
	}

	_instances_dirty = true;
}

void InstancedMeshData::set_positions(std::span<const float> p_xyz) {
	const uint32_t count = static_cast<uint32_t>(p_xyz.size() / 3);
	if (count == 0) {
		_count = 0;
		return;
	}

	_count = count;
	_pack_transforms(p_xyz);
}

void InstancedMeshData::set_transforms(std::span<const float> p_mat4x4_col_major) {
	const uint32_t count = static_cast<uint32_t>(p_mat4x4_col_major.size() / 16);
	if (count == 0) {
		_count = 0;
		return;
	}

	_count = count;
	_ensure_capacity(count);
	_ensure_default_materials(count);

	ScopedBufferMap<GpuInstanceData> dst(_instance_buffer.handle);

	for (uint32_t i = 0; i < count; ++i) {
		std::memcpy(&dst[i].transform, p_mat4x4_col_major.data() + static_cast<size_t>(i) * 16,
				sizeof(gpukit::Mat4));
		dst[i].material_id = i;
	}

	_instances_dirty = true;
}

void InstancedMeshData::set_scales_uniform(float p_scale) {
	_uniform_scale = p_scale;
	_scale_mode = ScaleMode::UNIFORM;
	_scales.clear();

	if (_count > 0 && _instance_buffer.handle != GL_NULL_HANDLE && _rotations.empty() &&
			_directions.empty()) {
		ScopedBufferMap<GpuInstanceData> dst(_instance_buffer.handle);

		for (uint32_t i = 0; i < _count; ++i) {
			dst[i].transform[0].x = p_scale;
			dst[i].transform[1].y = p_scale;
			dst[i].transform[2].z = p_scale;
		}

		_instances_dirty = true;
	}
}

void InstancedMeshData::set_scales_per_instance(std::span<const float> p_scales) {
	_scale_mode = ScaleMode::PER_INSTANCE_SCALAR;
	_scales.assign(p_scales.begin(), p_scales.end());

	if (p_scales.empty()) {
		return;
	}

	if (_count > 0 && _instance_buffer.handle != GL_NULL_HANDLE && _rotations.empty() &&
			_directions.empty()) {
		const uint32_t n = std::min(_count, static_cast<uint32_t>(p_scales.size()));
		ScopedBufferMap<GpuInstanceData> dst(_instance_buffer.handle);

		for (uint32_t i = 0; i < n; ++i) {
			dst[i].transform[0].x = p_scales[i];
			dst[i].transform[1].y = p_scales[i];
			dst[i].transform[2].z = p_scales[i];
		}

		_instances_dirty = true;
	}
}

void InstancedMeshData::set_scales_vec3(std::span<const float> p_xyz) {
	_scale_mode = ScaleMode::PER_INSTANCE_VEC3;
	_scales.assign(p_xyz.begin(), p_xyz.end());

	const uint32_t count = static_cast<uint32_t>(p_xyz.size() / 3);
	if (count == 0) {
		return;
	}

	if (_count > 0 && _instance_buffer.handle != GL_NULL_HANDLE && _rotations.empty() &&
			_directions.empty()) {
		const uint32_t n = std::min(_count, count);
		ScopedBufferMap<GpuInstanceData> dst(_instance_buffer.handle);

		for (uint32_t i = 0; i < n; ++i) {
			const size_t base = static_cast<size_t>(i) * 3;
			dst[i].transform[0].x = p_xyz[base + 0];
			dst[i].transform[1].y = p_xyz[base + 1];
			dst[i].transform[2].z = p_xyz[base + 2];
		}

		_instances_dirty = true;
	}
}

void InstancedMeshData::set_rotations(std::span<const float> p_euler_xyz) {
	_directions.clear();
	_rotations.assign(p_euler_xyz.begin(), p_euler_xyz.end());
}

void InstancedMeshData::set_directions(std::span<const float> p_dir_xyz) {
	_rotations.clear();
	_directions.assign(p_dir_xyz.begin(), p_dir_xyz.end());
}

void InstancedMeshData::set_colors_rgba(std::span<const float> p_rgba) {
	const uint32_t count = static_cast<uint32_t>(p_rgba.size() / 4);
	if (count == 0) {
		return;
	}

	_ensure_capacity(std::max(_count, count));

	ScopedBufferMap<GpuMaterialData> dst(_material_buffer.handle);

	for (uint32_t i = 0; i < count; ++i) {
		const size_t base = static_cast<size_t>(i) * 4;
		dst[i].base_color = gpukit::Color(
				p_rgba[base + 0], p_rgba[base + 1], p_rgba[base + 2], p_rgba[base + 3]);
		dst[i].diffuse_tex_id = 0;
	}

	_material_initialized_count = std::max(_material_initialized_count, count);
	_materials_dirty = true;
}

void InstancedMeshData::set_colors_rgb(std::span<const float> p_rgb) {
	const uint32_t count = static_cast<uint32_t>(p_rgb.size() / 3);
	if (count == 0) {
		return;
	}

	_ensure_capacity(std::max(_count, count));

	ScopedBufferMap<GpuMaterialData> dst(_material_buffer.handle);

	for (uint32_t i = 0; i < count; ++i) {
		const size_t base = static_cast<size_t>(i) * 3;
		dst[i].base_color = gpukit::Color(p_rgb[base + 0], p_rgb[base + 1], p_rgb[base + 2], 1.0f);
		dst[i].diffuse_tex_id = 0;
	}

	_material_initialized_count = std::max(_material_initialized_count, count);
	_materials_dirty = true;
}

void InstancedMeshData::get_positions(std::span<float> p_out_xyz) const {
	const uint32_t count = static_cast<uint32_t>(p_out_xyz.size() / 3);
	if (count == 0 || _instance_buffer.handle == GL_NULL_HANDLE) {
		return;
	}

	const uint32_t n = std::min(count, _count);
	ScopedBufferMap<const GpuInstanceData> src(_instance_buffer.handle);

	for (uint32_t i = 0; i < n; ++i) {
		const gpukit::Vec4f& t = src[i].transform[3];
		const size_t base = static_cast<size_t>(i) * 3;
		p_out_xyz[base + 0] = t.x;
		p_out_xyz[base + 1] = t.y;
		p_out_xyz[base + 2] = t.z;
	}
}

void InstancedMeshData::reserve(uint32_t p_capacity) { _ensure_capacity(p_capacity); }

void InstancedMeshData::clear() {
	_count = 0;
	_scales.clear();
	_rotations.clear();
	_directions.clear();
	_uniform_scale = 1.0f;
	_scale_mode = ScaleMode::UNIFORM;
	_instances_dirty = false;
	_materials_dirty = false;
}

void InstancedMeshData::sync_gpu() {
	if (_instances_dirty && _instance_buffer.handle != GL_NULL_HANDLE) {
		gpukit::buffer_flush(_instance_buffer.handle);
		_instances_dirty = false;
	}
	if (_materials_dirty && _material_buffer.handle != GL_NULL_HANDLE) {
		gpukit::buffer_flush(_material_buffer.handle);
		_materials_dirty = false;
	}
}

} //namespace glsim
