#include "core/gpu_context.h"

#include "core/assert.h"

namespace glsim {

GpuContext::~GpuContext() { _shutdown(); }

GpuContext::GpuContext(GpuContext&& other) noexcept :
		_device(other._device), _has_surface(other._has_surface) {
	other._device = GL_NULL_HANDLE;
	other._has_surface = false;
}

GpuContext& GpuContext::operator=(GpuContext&& other) noexcept {
	if (this != &other) {
		_shutdown();
		_device = other._device;
		_has_surface = other._has_surface;
		other._device = GL_NULL_HANDLE;
		other._has_surface = false;
	}
	return *this;
}

void GpuContext::init_headless() {
	if (_device != GL_NULL_HANDLE) {
		gpukit::select_device(_device);
		return;
	}

	gpukit::DeviceCreateInfo create_info = {
		.required_features = gpukit::DEVICE_FEATURE_NONE,
	};

#ifdef GL_DEBUG_BUILD
	create_info.required_features |= gpukit::DEVICE_FEATURE_VALIDATION_LAYERS;
#endif

	auto res = gpukit::init(create_info);
	GL_ASSERT(res.is_ok(), "[GpuContext] Failed to initialize headless gpukit device.");
	_device = res.value();
	_has_surface = false;
}

void GpuContext::init_with_surface(void* connection_handle, void* window_handle) {
	if (_device != GL_NULL_HANDLE) {
		if (_has_surface) {
			gpukit::select_device(_device);
			GL_ASSERT(gpukit::attach_surface(connection_handle, window_handle).is_ok(),
					"[GpuContext] Failed to attach window surface.");
			return;
		}
		// Upgrade previously initialized headless device to a surface-capable device
		_shutdown();
	}

	gpukit::DeviceCreateInfo create_info = {
		.required_features = gpukit::DEVICE_FEATURE_SWAPCHAIN_BIT |
				gpukit::DEVICE_FEATURE_ENSURE_SURFACE_SUPPORT,
		.native_connection_handle = connection_handle,
		.native_window_handle = window_handle,
	};

#ifdef GL_DEBUG_BUILD
	create_info.required_features |= gpukit::DEVICE_FEATURE_VALIDATION_LAYERS;
#endif

	auto res = gpukit::init(create_info);
	GL_ASSERT(res.is_ok(), "[GpuContext] Failed to initialize gpukit device with surface.");
	_device = res.value();
	_has_surface = true;
}

bool GpuContext::is_initialized() const { return _device != GL_NULL_HANDLE; }

gpukit::DeviceHandle GpuContext::get_device() {
	if (_device == GL_NULL_HANDLE) {
		init_headless();
	}
	return _device;
}

void GpuContext::select() {
	if (_device == GL_NULL_HANDLE) {
		init_headless();
	} else {
		gpukit::select_device(_device);
	}
}

void GpuContext::_shutdown() {
	if (_device != GL_NULL_HANDLE) {
		gpukit::select_device(_device);
		gpukit::device_wait();
		gpukit::shutdown(_device);
		_device = GL_NULL_HANDLE;
		_has_surface = false;
	}
}

} //namespace glsim
