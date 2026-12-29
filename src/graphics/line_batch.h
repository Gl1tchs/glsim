#pragma once

#include "gpukit/color.h"
#include "gpukit/device.h"
#include "gpukit/types.h"
#include "gpukit/vector.h"

#include <span>

namespace glsim {

/**
 * Engine-managed dynamic line batch for rays, streamlines, field lines, and grids.
 * Stores LineVertex { position, color } pairs in a unified-memory BDA buffer
 * rendered as LINE_LIST in OverlayPass.
 */
class LineBatchData {
public:
	struct LineVertex {
		gpukit::Vec4f position;
		gpukit::Vec4f color;
	};

	LineBatchData() = default;
	~LineBatchData();

	LineBatchData(const LineBatchData&) = delete;
	LineBatchData& operator=(const LineBatchData&) = delete;

	void set_segments(std::span<const float> p_xyz);
	void set_polyline(std::span<const float> p_xyz);
	void set_color_uniform(const gpukit::Color& p_color);
	void set_colors_rgba(std::span<const float> p_rgba);
	void set_colors_rgb(std::span<const float> p_rgb);
	void clear();

	uint32_t vertex_count() const { return _vertex_count; }
	bool empty() const { return _vertex_count < 2; }
	gpukit::BufferDeviceAddress vertex_buffer_address() const { return _vertex_buffer.address; }

private:
	struct DeviceBuffer {
		gpukit::Buffer handle = GL_NULL_HANDLE;
		gpukit::BufferDeviceAddress address = 0;
		uint32_t capacity = 0;
	};

	void _ensure_capacity(uint32_t p_required_vertices);
	void _free_buffer();

	uint32_t _vertex_count = 0;
	gpukit::Vec4f _uniform_color = gpukit::Vec4f(1.0f, 1.0f, 1.0f, 1.0f);
	DeviceBuffer _vertex_buffer;
};

} //namespace glsim
