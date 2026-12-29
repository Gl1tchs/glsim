#include "graphics/line_batch.h"

#include <algorithm>

namespace glsim {

LineBatchData::~LineBatchData() { _free_buffer(); }

void LineBatchData::set_segments(std::span<const float> p_xyz) {
	const uint32_t vertex_count = static_cast<uint32_t>(p_xyz.size() / 3);
	if (vertex_count < 2) {
		clear();
		return;
	}

	// Ensure even vertex count for LINE_LIST
	const uint32_t count = vertex_count & ~1U;
	_ensure_capacity(count);

	auto* dst = reinterpret_cast<LineVertex*>(gpukit::buffer_map(_vertex_buffer.handle).value());

	for (uint32_t i = 0; i < count; ++i) {
		const size_t base = static_cast<size_t>(i) * 3;
		dst[i].position = gpukit::Vec4f(p_xyz[base + 0], p_xyz[base + 1], p_xyz[base + 2], 1.0f);

		if (i >= _vertex_count) {
			dst[i].color = _uniform_color;
		}
	}

	gpukit::buffer_unmap(_vertex_buffer.handle);

	_vertex_count = count;
}

void LineBatchData::set_polyline(std::span<const float> p_xyz) {
	const uint32_t point_count = static_cast<uint32_t>(p_xyz.size() / 3);
	if (point_count < 2) {
		clear();
		return;
	}

	const uint32_t seg_verts = (point_count - 1) * 2;
	_ensure_capacity(seg_verts);

	auto* dst = reinterpret_cast<LineVertex*>(gpukit::buffer_map(_vertex_buffer.handle).value());

	for (uint32_t i = 0; i + 1 < point_count; ++i) {
		const uint32_t v0 = i * 2;
		const uint32_t v1 = v0 + 1;
		const size_t b0 = static_cast<size_t>(i) * 3;
		const size_t b1 = static_cast<size_t>(i + 1) * 3;

		dst[v0].position = gpukit::Vec4f(p_xyz[b0 + 0], p_xyz[b0 + 1], p_xyz[b0 + 2], 1.0f);
		dst[v1].position = gpukit::Vec4f(p_xyz[b1 + 0], p_xyz[b1 + 1], p_xyz[b1 + 2], 1.0f);

		if (v0 >= _vertex_count) {
			dst[v0].color = _uniform_color;
		}
		if (v1 >= _vertex_count) {
			dst[v1].color = _uniform_color;
		}
	}

	gpukit::buffer_unmap(_vertex_buffer.handle);

	_vertex_count = seg_verts;
}

void LineBatchData::set_color_uniform(const gpukit::Color& p_color) {
	_uniform_color = gpukit::Vec4f(p_color.r, p_color.g, p_color.b, p_color.a);
	if (_vertex_count == 0 || _vertex_buffer.handle == GL_NULL_HANDLE) {
		return;
	}

	auto* dst = reinterpret_cast<LineVertex*>(gpukit::buffer_map(_vertex_buffer.handle).value());

	for (uint32_t i = 0; i < _vertex_count; ++i) {
		dst[i].color = _uniform_color;
	}

	gpukit::buffer_unmap(_vertex_buffer.handle);
}

void LineBatchData::set_colors_rgba(std::span<const float> p_rgba) {
	const uint32_t count = static_cast<uint32_t>(p_rgba.size() / 4);
	if (count == 0 || _vertex_count == 0) {
		return;
	}

	auto* dst = reinterpret_cast<LineVertex*>(gpukit::buffer_map(_vertex_buffer.handle).value());
	const uint32_t n = std::min(_vertex_count, count);

	for (uint32_t i = 0; i < n; ++i) {
		const size_t base = static_cast<size_t>(i) * 4;
		dst[i].color = gpukit::Vec4f(
				p_rgba[base + 0], p_rgba[base + 1], p_rgba[base + 2], p_rgba[base + 3]);
	}

	gpukit::buffer_unmap(_vertex_buffer.handle);
}

void LineBatchData::set_colors_rgb(std::span<const float> p_rgb) {
	const uint32_t count = static_cast<uint32_t>(p_rgb.size() / 3);
	if (count == 0 || _vertex_count == 0) {
		return;
	}

	auto* dst = reinterpret_cast<LineVertex*>(gpukit::buffer_map(_vertex_buffer.handle).value());
	const uint32_t n = std::min(_vertex_count, count);

	for (uint32_t i = 0; i < n; ++i) {
		const size_t base = static_cast<size_t>(i) * 3;
		dst[i].color = gpukit::Vec4f(p_rgb[base + 0], p_rgb[base + 1], p_rgb[base + 2], 1.0f);
	}

	gpukit::buffer_unmap(_vertex_buffer.handle);
}

void LineBatchData::clear() { _vertex_count = 0; }

void LineBatchData::_ensure_capacity(uint32_t p_required_vertices) {
	if (p_required_vertices <= _vertex_buffer.capacity && _vertex_buffer.handle != GL_NULL_HANDLE) {
		return;
	}

	const uint32_t new_cap = std::max<uint32_t>(
			p_required_vertices, std::max<uint32_t>(_vertex_buffer.capacity * 2, 64));

	if (_vertex_buffer.handle != GL_NULL_HANDLE) {
		gpukit::device_wait();
		_free_buffer();
	}

	const size_t bytes = static_cast<size_t>(new_cap) * sizeof(LineVertex);
	_vertex_buffer.handle = gpukit::buffer_create(bytes,
			gpukit::BUFFER_USAGE_STORAGE_BUFFER_BIT |
					gpukit::BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
			gpukit::MemoryAllocationType::CPU)
									.value();
	_vertex_buffer.address = gpukit::buffer_get_device_address(_vertex_buffer.handle).value();
	_vertex_buffer.capacity = new_cap;
}

void LineBatchData::_free_buffer() {
	if (_vertex_buffer.handle != GL_NULL_HANDLE) {
		gpukit::buffer_free(_vertex_buffer.handle);
		_vertex_buffer.handle = GL_NULL_HANDLE;
		_vertex_buffer.address = 0;
		_vertex_buffer.capacity = 0;
	}
}

} //namespace glsim
