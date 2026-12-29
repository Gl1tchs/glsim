#pragma once

#include "gpukit/device.h"

namespace glsim {

class GpuContext {
public:
	GpuContext() = default;
	~GpuContext();

	GpuContext(const GpuContext&) = delete;
	GpuContext& operator=(const GpuContext&) = delete;
	GpuContext(GpuContext&& other) noexcept;
	GpuContext& operator=(GpuContext&& other) noexcept;

	void init_headless();
	void init_with_surface(void* connection_handle, void* window_handle);

	bool is_initialized() const;

	gpukit::DeviceHandle get_device();

	void select();

private:
	void _shutdown();

private:
	gpukit::DeviceHandle _device = GL_NULL_HANDLE;
	bool _has_surface = false;
};

} //namespace glsim
