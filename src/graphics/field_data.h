#pragma once

#include "gpukit/device.h"
#include "gpukit/types.h"

#include <span>

namespace glsim {

enum class Colormap : uint32_t {
	RDBU = 0,
	INFERNO = 1,
	VIRIDIS = 2,
	MAGMA = 3,
	CYAN_HOT = 4,
	GRAYSCALE = 5,
};

/**
 * Engine-managed 2D scalar field buffer for live MLX/NumPy visualization.
 * Stores a float32 grid (and optional dielectric/structure overlay grid) in
 * unified-memory BDA storage buffers sampled directly in the overlay shader.
 */
class FieldData {
public:
	FieldData() = default;
	~FieldData();

	FieldData(const FieldData&) = delete;
	FieldData& operator=(const FieldData&) = delete;

	void set_values(std::span<const float> p_values, uint32_t p_width, uint32_t p_height);
	void set_overlay(std::span<const float> p_overlay, uint32_t p_width, uint32_t p_height);
	void clear_overlay();
	void clear();

	uint32_t width() const { return _width; }
	uint32_t height() const { return _height; }
	bool empty() const { return _width == 0 || _height == 0; }
	bool has_overlay() const { return _has_overlay; }

	gpukit::BufferDeviceAddress field_buffer_address() const { return _field_buffer.address; }
	gpukit::BufferDeviceAddress overlay_buffer_address() const { return _overlay_buffer.address; }

private:
	struct DeviceBuffer {
		gpukit::Buffer handle = GL_NULL_HANDLE;
		gpukit::BufferDeviceAddress address = 0;
		uint32_t capacity = 0;
	};

	void _ensure_buffer(DeviceBuffer& p_buf, uint32_t p_required_floats);
	void _free_buffer(DeviceBuffer& p_buf);

	uint32_t _width = 0;
	uint32_t _height = 0;
	bool _has_overlay = false;

	DeviceBuffer _field_buffer;
	DeviceBuffer _overlay_buffer;
};

} //namespace glsim
