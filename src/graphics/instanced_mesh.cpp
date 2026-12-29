#include "graphics/instanced_mesh.h"

#include "gpukit/color.h"
#include "gpukit/matrix.h"

namespace glsim {

namespace {

constexpr uint32_t MIN_BUFFER_CAPACITY = 256;

struct GpuInstanceData {
	gpukit::Mat4 transform;
	uint32_t material_id;
	uint32_t _padding[3];
};

struct GpuMaterialData {
	gpukit::Color base_color;
	uint32_t diffuse_tex_id;
	uint32_t _padding[3];
};

template <typename T> class ScopedBufferMap {
public:
	explicit ScopedBufferMap(gpukit::Buffer buffer) :
			_buffer(buffer), _data(reinterpret_cast<T*>(gpukit::buffer_map(buffer).value())) {}

	~ScopedBufferMap() { gpukit::buffer_unmap(_buffer); }

	ScopedBufferMap(const ScopedBufferMap&) = delete;
	ScopedBufferMap& operator=(const ScopedBufferMap&) = delete;

	T* data() const { return _data; }
	T& operator[](size_t index) const { return _data[index]; }

private:
	gpukit::Buffer _buffer;
	T* _data;
};

} //namespace

InstancedMeshData::~InstancedMeshData() {
	_free_buffer(_instance_buffer);
	_free_buffer(_material_buffer);
}

void InstancedMeshData::_free_buffer(DeviceBuffer& buffer) {
	if (buffer.handle != GL_NULL_HANDLE) {
		gpukit::buffer_free(buffer.handle);
		buffer.handle = GL_NULL_HANDLE;
		buffer.address = 0;
	}
}

void InstancedMeshData::_reallocate_buffer(DeviceBuffer& buffer, uint64_t size) {
	_free_buffer(buffer);

	constexpr gpukit::BufferUsageFlags usage = gpukit::BUFFER_USAGE_STORAGE_BUFFER_BIT |
			gpukit::BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
	buffer.handle = gpukit::buffer_create(size, usage, gpukit::MemoryAllocationType::CPU).value();
	buffer.address = gpukit::buffer_get_device_address(buffer.handle).value();
}

void InstancedMeshData::_ensure_capacity(uint32_t count) {
	if (count <= _capacity) {
		return;
	}

	const uint32_t new_cap = std::max(count, std::max(_capacity * 2, MIN_BUFFER_CAPACITY));
	if (_instance_buffer.handle != GL_NULL_HANDLE || _material_buffer.handle != GL_NULL_HANDLE) {
		gpukit::device_wait();
	}

	_reallocate_buffer(_instance_buffer, sizeof(GpuInstanceData) * new_cap);
	_reallocate_buffer(_material_buffer, sizeof(GpuMaterialData) * new_cap);

	_capacity = new_cap;
	_material_initialized_count = 0;
}

void InstancedMeshData::_ensure_default_materials(uint32_t count) {
	if (_material_initialized_count >= count) {
		return;
	}

	ScopedBufferMap<GpuMaterialData> dst(_material_buffer.handle);
	for (uint32_t i = _material_initialized_count; i < count; ++i) {
		dst[i].base_color = gpukit::COLOR_WHITE;
		dst[i].diffuse_tex_id = 0;
	}

	_material_initialized_count = count;
	_materials_dirty = true;
}

void InstancedMeshData::_pack_transforms(const float* xyz, uint32_t count) {
	_ensure_capacity(count);
	_ensure_default_materials(count);

	ScopedBufferMap<GpuInstanceData> dst(_instance_buffer.handle);
	const bool has_rot = (_rotations.size() >= static_cast<size_t>(count) * 3);

	for (uint32_t i = 0; i < count; ++i) {
		const size_t base = static_cast<size_t>(i) * 3;
		const float px = xyz[base + 0];
		const float py = xyz[base + 1];
		const float pz = xyz[base + 2];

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

		if (!has_rot) {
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

void InstancedMeshData::set_positions(const float* xyz, uint32_t count) {
	if (!xyz || count == 0) {
		_count = 0;
		return;
	}

	_count = count;
	_pack_transforms(xyz, count);
}

void InstancedMeshData::set_transforms(const float* mat4x4_col_major, uint32_t count) {
	if (!mat4x4_col_major || count == 0) {
		_count = 0;
		return;
	}

	_count = count;
	_ensure_capacity(count);
	_ensure_default_materials(count);

	ScopedBufferMap<GpuInstanceData> dst(_instance_buffer.handle);
	for (uint32_t i = 0; i < count; ++i) {
		std::memcpy(&dst[i].transform, mat4x4_col_major + static_cast<size_t>(i) * 16,
				sizeof(gpukit::Mat4));
		dst[i].material_id = i;
	}

	_instances_dirty = true;
}

void InstancedMeshData::set_scales_uniform(float scale) {
	_uniform_scale = scale;
	_scale_mode = ScaleMode::UNIFORM;
	_scales.clear();

	if (_count > 0 && _instance_buffer.handle != GL_NULL_HANDLE && _rotations.empty()) {
		ScopedBufferMap<GpuInstanceData> dst(_instance_buffer.handle);
		for (uint32_t i = 0; i < _count; ++i) {
			dst[i].transform[0].x = scale;
			dst[i].transform[1].y = scale;
			dst[i].transform[2].z = scale;
		}
		_instances_dirty = true;
	}
}

void InstancedMeshData::set_scales_per_instance(const float* scales, uint32_t count) {
	_scale_mode = ScaleMode::PER_INSTANCE_SCALAR;
	_scales.resize(count);

	if (!scales || count == 0) {
		return;
	}

	std::memcpy(_scales.data(), scales, static_cast<size_t>(count) * sizeof(float));

	if (_count > 0 && _instance_buffer.handle != GL_NULL_HANDLE && _rotations.empty()) {
		const uint32_t n = std::min(_count, count);
		ScopedBufferMap<GpuInstanceData> dst(_instance_buffer.handle);
		for (uint32_t i = 0; i < n; ++i) {
			dst[i].transform[0].x = scales[i];
			dst[i].transform[1].y = scales[i];
			dst[i].transform[2].z = scales[i];
		}
		_instances_dirty = true;
	}
}

void InstancedMeshData::set_scales_vec3(const float* xyz, uint32_t count) {
	_scale_mode = ScaleMode::PER_INSTANCE_VEC3;
	_scales.resize(static_cast<size_t>(count) * 3);

	if (!xyz || count == 0) {
		return;
	}

	std::memcpy(_scales.data(), xyz, static_cast<size_t>(count) * 3 * sizeof(float));

	if (_count > 0 && _instance_buffer.handle != GL_NULL_HANDLE && _rotations.empty()) {
		const uint32_t n = std::min(_count, count);
		ScopedBufferMap<GpuInstanceData> dst(_instance_buffer.handle);
		for (uint32_t i = 0; i < n; ++i) {
			const size_t base = static_cast<size_t>(i) * 3;
			dst[i].transform[0].x = xyz[base + 0];
			dst[i].transform[1].y = xyz[base + 1];
			dst[i].transform[2].z = xyz[base + 2];
		}
		_instances_dirty = true;
	}
}

void InstancedMeshData::set_rotations(const float* euler_xyz, uint32_t count) {
	if (!euler_xyz || count == 0) {
		_rotations.clear();
		return;
	}

	_rotations.resize(static_cast<size_t>(count) * 3);
	std::memcpy(_rotations.data(), euler_xyz, static_cast<size_t>(count) * 3 * sizeof(float));
}

void InstancedMeshData::set_colors_rgba(const float* rgba, uint32_t count) {
	if (!rgba || count == 0) {
		return;
	}

	_ensure_capacity(std::max(_count, count));

	ScopedBufferMap<GpuMaterialData> dst(_material_buffer.handle);
	for (uint32_t i = 0; i < count; ++i) {
		const size_t base = static_cast<size_t>(i) * 4;
		dst[i].base_color =
				gpukit::Color(rgba[base + 0], rgba[base + 1], rgba[base + 2], rgba[base + 3]);
		dst[i].diffuse_tex_id = 0;
	}

	_material_initialized_count = std::max(_material_initialized_count, count);
	_materials_dirty = true;
}

void InstancedMeshData::set_colors_rgb(const float* rgb, uint32_t count) {
	if (!rgb || count == 0) {
		return;
	}

	_ensure_capacity(std::max(_count, count));

	ScopedBufferMap<GpuMaterialData> dst(_material_buffer.handle);
	for (uint32_t i = 0; i < count; ++i) {
		const size_t base = static_cast<size_t>(i) * 3;
		dst[i].base_color = gpukit::Color(rgb[base + 0], rgb[base + 1], rgb[base + 2], 1.0f);
		dst[i].diffuse_tex_id = 0;
	}

	_material_initialized_count = std::max(_material_initialized_count, count);
	_materials_dirty = true;
}

void InstancedMeshData::get_positions(float* out_xyz, uint32_t count) const {
	if (!out_xyz || count == 0 || _instance_buffer.handle == GL_NULL_HANDLE) {
		return;
	}

	const uint32_t n = std::min(count, _count);
	gpukit::buffer_invalidate(_instance_buffer.handle);

	ScopedBufferMap<const GpuInstanceData> src(_instance_buffer.handle);
	for (uint32_t i = 0; i < n; ++i) {
		const size_t base = static_cast<size_t>(i) * 3;
		out_xyz[base + 0] = src[i].transform[3].x;
		out_xyz[base + 1] = src[i].transform[3].y;
		out_xyz[base + 2] = src[i].transform[3].z;
	}
}

void InstancedMeshData::reserve(uint32_t capacity) { _ensure_capacity(capacity); }

void InstancedMeshData::clear() {
	_count = 0;
	_material_initialized_count = 0;
	_instances_dirty = false;
	_materials_dirty = false;
}

void InstancedMeshData::sync_gpu() {
	if (_count > 0 && _material_initialized_count < _count) {
		_ensure_default_materials(_count);
	}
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
