#include "bindings.h"
#include "core/gpu_context.h"
#include "core/system.h"
#include "core/timer.h"
#include "gpukit/vector.h"
#include "graphics/rendering_system.h"
#include "graphics/window.h"
#include "physics/physics_system.h"

#include <memory>

namespace glsim {

void bind_systems(py::module_& m) {
	py::class_<Timer>(m, "Timer")
			.def(py::init<>())
			.def("reset", &Timer::reset)
			.def("tick", &Timer::tick)
			.def("get_delta_time", &Timer::get_delta_time)
			.def("get_delta_milliseconds", &Timer::get_delta_milliseconds)
			.def("get_total_time", &Timer::get_total_time);

	py::class_<GpuContext>(m, "GpuContext").def(py::init<>()).def("select", &GpuContext::select);

	py::class_<Window, py::smart_holder>(m, "Window")
			.def(py::init<GpuContext&, const gpukit::Vec2u&, const char*>(), py::keep_alive<1, 2>())
			.def("should_close", &Window::should_close)
			.def("get_size", &Window::get_size)
			.def("poll_events", &Window::poll_events);

	py::class_<RenderingSystem, System, py::smart_holder>(m, "RenderingSystem")
			.def(py::init<GpuContext&, std::shared_ptr<Window>>(), py::keep_alive<1, 2>())
			.def_property("clear_color", &RenderingSystem::get_clear_color,
					&RenderingSystem::set_clear_color, py::return_value_policy::reference_internal)
			.def_property("ambient_color", &RenderingSystem::get_ambient_color,
					&RenderingSystem::set_ambient_color,
					py::return_value_policy::reference_internal);

	py::class_<PhysicsSystem, System, py::smart_holder>(m, "PhysicsSystem")
			.def(py::init<>())
			.def(py::init<GpuContext&>(), py::keep_alive<1, 2>())
			.def("set_gravity", &PhysicsSystem::set_gravity)
			.def("get_gravity", &PhysicsSystem::get_gravity,
					py::return_value_policy::reference_internal)
			.def("set_fixed_timestep", &PhysicsSystem::set_fixed_timestep)
			.def("get_fixed_timestep", &PhysicsSystem::get_fixed_timestep);
}

} // namespace glsim
