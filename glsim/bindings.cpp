#include "bindings/bindings.h"

namespace glsim {

PYBIND11_MODULE(_glsim, m, py::mod_gil_not_used()) {
	bind_math(m);
	bind_components(m);
	bind_ecs(m);
	bind_systems(m);
	bind_input(m);

	// Release Python event callbacks while the interpreter is still alive
	m.add_object("_cleanup", py::capsule([]() { cleanup_input_subscriptions(); }));
}

} // namespace glsim
