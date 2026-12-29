#pragma once

#include "core/event_system.h"

namespace glsim {

class Input {
public:
	static void init();

	static bool is_key_pressed_once(KeyCode key);

	static bool is_key_pressed(KeyCode key);

	static bool is_key_released(KeyCode key);

	static bool is_mouse_pressed(MouseButton button);

	static bool is_mouse_released(MouseButton button);

	static gpukit::Vec2f get_mouse_position();

	static gpukit::Vec2f get_scroll_offset();
};

} //namespace glsim
