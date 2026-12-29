#pragma once

#include "core/event_system.h"
#include "core/gpu_context.h"
#include "gpukit/vector.h"

#ifndef GL_HEADLESS
#include <SDL2/SDL_video.h>
#endif

namespace glsim {

class Window {
public:
	Window(GpuContext& ctx, const gpukit::Vec2u& size, const char* title);
	~Window();

	bool should_close() const;

	void poll_events() const;

	/**
	 * @returns `Image` handle if succeed, `GL_NULL_HANDLE` otherwise
	 */
	gpukit::Image get_target(gpukit::Semaphore wait_sem, uint32_t* o_image_index = nullptr);

	void present(gpukit::Semaphore signal_sem);

	void on_resize(const gpukit::Vec2u& size);

	const gpukit::Vec2u& get_size() const;

	gpukit::DataFormat get_swapchain_format() const;

	uint32_t get_swapchain_image_count() const;

private:
	mutable gpukit::Vec2u _size;

#ifndef GL_HEADLESS
	SDL_Window* _window = nullptr;
#endif
	gpukit::Swapchain _swapchain = GL_NULL_HANDLE;

	gpukit::CommandQueue _graphics_queue = GL_NULL_HANDLE;
	gpukit::CommandQueue _present_queue = GL_NULL_HANDLE;

	event::SubscriptionId _close_sub_id = 0;

	bool _window_should_close = false;
};

} //namespace glsim
