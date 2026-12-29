#include "bindings.h"
#include "core/gpu_context.h"
#include "core/system.h"
#include "core/timer.h"
#include "gpukit/vector.h"
#include "graphics/rendering_system.h"
#include "graphics/window.h"
#include "physics/constraints.h"
#include "physics/physics_system.h"

#include <pybind11/native_enum.h>
#include <pybind11/stl.h>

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

	py::class_<ContactEvent>(m, "ContactEvent")
			.def_readonly("entity_a", &ContactEvent::entity_a)
			.def_readonly("entity_b", &ContactEvent::entity_b)
			.def_readonly("point", &ContactEvent::point)
			.def_readonly("normal", &ContactEvent::normal)
			.def_readonly("penetration", &ContactEvent::penetration)
			.def_readonly("is_trigger", &ContactEvent::is_trigger);

	py::class_<RaycastHit>(m, "RaycastHit")
			.def_readonly("entity", &RaycastHit::entity)
			.def_readonly("point", &RaycastHit::point)
			.def_readonly("normal", &RaycastHit::normal)
			.def_readonly("distance", &RaycastHit::distance);

	py::native_enum<ConstraintType>(m, "ConstraintType", "enum.IntEnum")
			.value("FIXED", ConstraintType::FIXED)
			.value("POINT", ConstraintType::POINT)
			.value("HINGE", ConstraintType::HINGE)
			.value("SLIDER", ConstraintType::SLIDER)
			.value("DISTANCE", ConstraintType::DISTANCE)
			.value("CONE", ConstraintType::CONE)
			.finalize();

	m.attr("INVALID_CONSTRAINT_HANDLE") = INVALID_CONSTRAINT_HANDLE;

	py::class_<FixedConstraintDesc>(m, "FixedConstraintDesc")
			.def(py::init<>())
			.def_readwrite("entity_a", &FixedConstraintDesc::entity_a)
			.def_readwrite("entity_b", &FixedConstraintDesc::entity_b)
			.def_readwrite("auto_detect_point", &FixedConstraintDesc::auto_detect_point)
			.def_readwrite("point", &FixedConstraintDesc::point);

	py::class_<PointConstraintDesc>(m, "PointConstraintDesc")
			.def(py::init<>())
			.def_readwrite("entity_a", &PointConstraintDesc::entity_a)
			.def_readwrite("entity_b", &PointConstraintDesc::entity_b)
			.def_readwrite("point", &PointConstraintDesc::point);

	py::class_<HingeConstraintDesc>(m, "HingeConstraintDesc")
			.def(py::init<>())
			.def_readwrite("entity_a", &HingeConstraintDesc::entity_a)
			.def_readwrite("entity_b", &HingeConstraintDesc::entity_b)
			.def_readwrite("point", &HingeConstraintDesc::point)
			.def_readwrite("hinge_axis", &HingeConstraintDesc::hinge_axis)
			.def_readwrite("limits_min", &HingeConstraintDesc::limits_min)
			.def_readwrite("limits_max", &HingeConstraintDesc::limits_max)
			.def_readwrite("max_friction_torque", &HingeConstraintDesc::max_friction_torque);

	py::class_<SliderConstraintDesc>(m, "SliderConstraintDesc")
			.def(py::init<>())
			.def_readwrite("entity_a", &SliderConstraintDesc::entity_a)
			.def_readwrite("entity_b", &SliderConstraintDesc::entity_b)
			.def_readwrite("slider_axis", &SliderConstraintDesc::slider_axis)
			.def_readwrite("limits_min", &SliderConstraintDesc::limits_min)
			.def_readwrite("limits_max", &SliderConstraintDesc::limits_max)
			.def_readwrite("max_friction_force", &SliderConstraintDesc::max_friction_force);

	py::class_<DistanceConstraintDesc>(m, "DistanceConstraintDesc")
			.def(py::init<>())
			.def_readwrite("entity_a", &DistanceConstraintDesc::entity_a)
			.def_readwrite("entity_b", &DistanceConstraintDesc::entity_b)
			.def_readwrite("point_a", &DistanceConstraintDesc::point_a)
			.def_readwrite("point_b", &DistanceConstraintDesc::point_b)
			.def_readwrite("min_distance", &DistanceConstraintDesc::min_distance)
			.def_readwrite("max_distance", &DistanceConstraintDesc::max_distance)
			.def_readwrite("spring_frequency", &DistanceConstraintDesc::spring_frequency)
			.def_readwrite("spring_damping", &DistanceConstraintDesc::spring_damping);

	py::class_<ConeConstraintDesc>(m, "ConeConstraintDesc")
			.def(py::init<>())
			.def_readwrite("entity_a", &ConeConstraintDesc::entity_a)
			.def_readwrite("entity_b", &ConeConstraintDesc::entity_b)
			.def_readwrite("point", &ConeConstraintDesc::point)
			.def_readwrite("twist_axis", &ConeConstraintDesc::twist_axis)
			.def_readwrite("half_cone_angle", &ConeConstraintDesc::half_cone_angle);

	py::class_<PhysicsSystem, System, py::smart_holder>(m, "PhysicsSystem")
			.def(py::init<>())
			.def(py::init<GpuContext&>(), py::keep_alive<1, 2>())
			.def("set_gravity", &PhysicsSystem::set_gravity)
			.def("get_gravity", &PhysicsSystem::get_gravity,
					py::return_value_policy::reference_internal)
			.def("set_fixed_timestep", &PhysicsSystem::set_fixed_timestep)
			.def("get_fixed_timestep", &PhysicsSystem::get_fixed_timestep)
			.def("set_collision_steps", &PhysicsSystem::set_collision_steps)
			.def("get_collision_steps", &PhysicsSystem::get_collision_steps)
			.def("get_contacts", &PhysicsSystem::get_contacts)
			.def("raycast", &PhysicsSystem::raycast, py::arg("origin"), py::arg("direction"),
					py::arg("max_distance") = 1000.0f)
			.def("add_fixed_constraint", &PhysicsSystem::add_fixed_constraint)
			.def("add_point_constraint", &PhysicsSystem::add_point_constraint)
			.def("add_hinge_constraint", &PhysicsSystem::add_hinge_constraint)
			.def("add_slider_constraint", &PhysicsSystem::add_slider_constraint)
			.def("add_distance_constraint", &PhysicsSystem::add_distance_constraint)
			.def("add_cone_constraint", &PhysicsSystem::add_cone_constraint)
			.def("remove_constraint", &PhysicsSystem::remove_constraint)
			.def("clear_constraints", &PhysicsSystem::clear_constraints)
			.def("get_constraint_count", &PhysicsSystem::get_constraint_count);
}

} // namespace glsim
