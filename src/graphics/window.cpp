#include "graphics/window.h"

#include "core/assert.h"
#include "core/event_system.h"
#include "core/input.h"
#include "core/log.h"
#include "gpukit/types.h"

#ifndef GL_HEADLESS
#include <gpukit_sdl2_glue.h>

#include <SDL2/SDL.h>
#include <SDL2/SDL_video.h>
#endif

namespace glsim {

Window::Window(GpuContext& ctx, const gpukit::Vec2u& size, const char* title) : _size(size) {
#ifndef GL_HEADLESS
	if (SDL_Init(SDL_INIT_VIDEO) < 0) {
		GL_LOG_ERROR("SDL could not initialize! SDL_Error: {}", SDL_GetError());
		return;
	}

	_window = SDL_CreateWindow(title, SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, size.x,
			size.y, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);

	if (_window == nullptr) {
		GL_LOG_ERROR("Window could not be created! SDL_Error: {}", SDL_GetError());
		SDL_Quit();
		return;
	}

	gpukit::DeviceCreateInfo surface_info = {};
	GL_ASSERT(gpukit::extract_sdl2_info(surface_info, _window),
			"[Window::Window()] Failed to extract native SDL2 window handles.");

	ctx.init_with_surface(surface_info.native_connection_handle, surface_info.native_window_handle);

	if (!gpukit::is_swapchain_supported()) {
		GL_ASSERT(false, "[Window::Window()] Swapchain is not supported.");
	}

	_graphics_queue = gpukit::queue_get(gpukit::QueueType::GRAPHICS).value();
	_present_queue = gpukit::queue_get(gpukit::QueueType::PRESENT).value();

	// Create swapchain
	_swapchain = gpukit::swapchain_create().value();
	gpukit::swapchain_resize(_graphics_queue, _swapchain, size, true /* vsync */);

	_close_sub_id = event::subscribe<WindowCloseEvent>(
			[this](const WindowCloseEvent&) { _window_should_close = true; });

	// Initialize input system
	Input::init();
#else
	ctx.select();
	(void)title;
#endif
}

Window::~Window() {
	if (_close_sub_id != 0) {
		event::unsubscribe<WindowCloseEvent>(_close_sub_id);
	}

	if (_swapchain != GL_NULL_HANDLE) {
		gpukit::device_wait();
		gpukit::swapchain_free(_swapchain);
		_swapchain = GL_NULL_HANDLE;
	}

#ifndef GL_HEADLESS
	if (_window != nullptr) {
		SDL_DestroyWindow(_window);
		_window = nullptr;
	}
	SDL_Quit();
#endif
}

bool Window::should_close() const { return _window_should_close; }

void Window::poll_events() const {
#ifndef GL_HEADLESS
	SDL_Event e;
	while (SDL_PollEvent(&e) != 0) {
		if (e.type == SDL_QUIT) {
			event::notify<WindowCloseEvent>(WindowCloseEvent{});
		}

		if (e.type == SDL_WINDOWEVENT) {
			if (e.window.event == SDL_WINDOWEVENT_RESIZED) {
				gpukit::Vec2u new_size((uint32_t)e.window.data1, (uint32_t)e.window.data2);

				_size = new_size;
				event::notify<WindowResizeEvent>(WindowResizeEvent{
						.size = new_size,
				});
			} else if (e.window.event == SDL_WINDOWEVENT_CLOSE) {
				event::notify<WindowCloseEvent>(WindowCloseEvent{});
			} else if (e.window.event == SDL_WINDOWEVENT_MINIMIZED) {
				event::notify<WindowMinimizeEvent>(WindowMinimizeEvent{});
			}
		}

		if (e.type == SDL_KEYDOWN) {
			if (e.key.repeat == 0) {
				event::notify<KeyPressEvent>(KeyPressEvent{
						.key_code = static_cast<KeyCode>(e.key.keysym.sym),
				});
			}
		}

		if (e.type == SDL_KEYUP) {
			event::notify<KeyReleaseEvent>(KeyReleaseEvent{
					.key_code = static_cast<KeyCode>(e.key.keysym.sym),
			});
		}

		if (e.type == SDL_TEXTINPUT) {
			event::notify<KeyTypeEvent>(KeyTypeEvent{
					.text = e.text.text,
			});
		}

		if (e.type == SDL_MOUSEMOTION) {
			event::notify<MouseMoveEvent>(MouseMoveEvent{
					.position = { (float)e.motion.x, (float)e.motion.y },
			});
		}

		if (e.type == SDL_MOUSEBUTTONDOWN) {
			event::notify<MousePressEvent>(MousePressEvent{
					.button_code = static_cast<MouseButton>(e.button.button),
			});
		}

		if (e.type == SDL_MOUSEBUTTONUP) {
			event::notify<MouseReleaseEvent>(MouseReleaseEvent{
					.button_code = static_cast<MouseButton>(e.button.button),
			});
		}

		if (e.type == SDL_MOUSEWHEEL) {
			event::notify<MouseScrollEvent>(MouseScrollEvent{
					.offset = { (float)e.wheel.x, (float)e.wheel.y },
			});
		}
	}
#endif
}

gpukit::Image Window::get_target(gpukit::Semaphore wait_sem, uint32_t* o_image_index) {
	if (_swapchain == GL_NULL_HANDLE) {
		return GL_NULL_HANDLE;
	}

	uint32_t image_index = 0;
	const auto acquire_result = gpukit::swapchain_acquire_image(_swapchain, wait_sem, &image_index);

	if (acquire_result.is_error()) {
		switch (acquire_result.error()) {
			case gpukit::Error::SWAPCHAIN_OUT_OF_DATE:
				on_resize(get_size());
				return GL_NULL_HANDLE;
			case gpukit::Error::SWAPCHAIN_SUBOPTIMAL:
				GL_LOG_FATAL("[Window::get_target] Failed to acquire swapchain image.");
				return GL_NULL_HANDLE;
			default:
				return GL_NULL_HANDLE;
		}
	}

	if (o_image_index) {
		*o_image_index = image_index;
	}

	return *acquire_result;
}

void Window::present(gpukit::Semaphore signal_sem) {
	if (_swapchain == GL_NULL_HANDLE) {
		return;
	}

	if (gpukit::queue_present(_present_queue, _swapchain, signal_sem).is_error()) {
		on_resize(get_size());
	}
}

void Window::on_resize(const gpukit::Vec2u& size) {
	if (_swapchain == GL_NULL_HANDLE || size.x == 0 || size.y == 0) {
		return;
	}
	gpukit::device_wait();
	gpukit::swapchain_resize(_graphics_queue, _swapchain, size, true);
}

const gpukit::Vec2u& Window::get_size() const { return _size; }

gpukit::DataFormat Window::get_swapchain_format() const {
	return gpukit::swapchain_get_format(_swapchain).value();
}

uint32_t Window::get_swapchain_image_count() const {
	return static_cast<uint32_t>(gpukit::swapchain_get_image_count(_swapchain).value());
}

} // namespace glsim
