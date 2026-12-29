#include "graphics/field_data.h"

#include <algorithm>

namespace glsim {

FieldData::~FieldData() {
	_free_buffer(_field_buffer);
	_free_buffer(_overlay_buffer);
}

void FieldData::set_values(std::span<const float> p_values, uint32_t p_width, uint32_t p_height) {
	const uint32_t count = p_width * p_height;
	if (p_values.size() < count || count == 0) {
		clear();
		return;
	}

	_ensure_buffer(_field_buffer, count);

	auto* mapped = reinterpret_cast<float*>(gpukit::buffer_map(_field_buffer.handle).value());

	std::ranges::copy_n(p_values.begin(), count, mapped);

	gpukit::buffer_unmap(_field_buffer.handle);

	_width = p_width;
	_height = p_height;
}

void FieldData::set_overlay(std::span<const float> p_overlay, uint32_t p_width, uint32_t p_height) {
	const uint32_t count = p_width * p_height;
	if (p_overlay.size() < count || count == 0) {
		clear_overlay();
		return;
	}

	_ensure_buffer(_overlay_buffer, count);

	auto* mapped = reinterpret_cast<float*>(gpukit::buffer_map(_overlay_buffer.handle).value());

	std::ranges::copy_n(p_overlay.begin(), count, mapped);

	gpukit::buffer_unmap(_overlay_buffer.handle);

	_has_overlay = true;
}

void FieldData::clear_overlay() { _has_overlay = false; }

void FieldData::clear() {
	_width = 0;
	_height = 0;
	_has_overlay = false;
}

void FieldData::_ensure_buffer(DeviceBuffer& p_buf, uint32_t p_required_floats) {
	if (p_required_floats <= p_buf.capacity && p_buf.handle != GL_NULL_HANDLE) {
		return;
	}

	if (p_buf.handle != GL_NULL_HANDLE) {
		gpukit::device_wait();
		_free_buffer(p_buf);
	}

	const size_t bytes = static_cast<size_t>(p_required_floats) * sizeof(float);
	p_buf.handle = gpukit::buffer_create(bytes,
			gpukit::BUFFER_USAGE_STORAGE_BUFFER_BIT |
					gpukit::BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
			gpukit::MemoryAllocationType::CPU)
						   .value();
	p_buf.address = gpukit::buffer_get_device_address(p_buf.handle).value();
	p_buf.capacity = p_required_floats;
}

void FieldData::_free_buffer(DeviceBuffer& p_buf) {
	if (p_buf.handle != GL_NULL_HANDLE) {
		gpukit::buffer_free(p_buf.handle);
		p_buf.handle = GL_NULL_HANDLE;
		p_buf.address = 0;
		p_buf.capacity = 0;
	}
}

} //namespace glsim
