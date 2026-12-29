#include "array_bridge.h"
#include "bindings.h"
#include "component_proxies.h"

#include <pybind11/native_enum.h>
#include <pybind11/operators.h>

#include <array>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace glsim {

void PyInstancedMeshProxy::set_positions(py::object p_positions) {
	// Single-pass direct pack straight from MLX unified memory / NumPy into GPU buffer
	auto view = as_contiguous_float32(std::move(p_positions));
	if (view.info.ndim != 2 || view.info.shape[1] != 3) {
		throw py::value_error("positions must have shape (N, 3)");
	}

	_get()->data->set_positions(view.span());
}

void PyInstancedMeshProxy::set_transforms(py::object p_transforms) {
	auto view = as_contiguous_float32(std::move(p_transforms));
	if (view.info.ndim != 3 || view.info.shape[1] != 4 || view.info.shape[2] != 4) {
		throw py::value_error("transforms must have shape (N, 4, 4)");
	}

	_get()->data->set_transforms(view.span());
}

void PyInstancedMeshProxy::set_scales(py::object p_scales) {
	if (py::isinstance<py::float_>(p_scales) || py::isinstance<py::int_>(p_scales)) {
		_get()->data->set_scales_uniform(p_scales.cast<float>());
		return;
	}

	auto view = as_contiguous_float32(std::move(p_scales));
	if (view.info.ndim == 1) {
		_get()->data->set_scales_per_instance(view.span());
	} else if (view.info.ndim == 2 && view.info.shape[1] == 3) {
		_get()->data->set_scales_vec3(view.span());
	} else {
		throw py::value_error("scales must be a float, shape (N,), or shape (N, 3)");
	}
}

void PyInstancedMeshProxy::set_rotations(py::object p_rotations) {
	if (!p_rotations || p_rotations.is_none()) {
		_get()->data->set_rotations({});
		return;
	}

	auto view = as_contiguous_float32(std::move(p_rotations));
	if (view.info.ndim != 2 || view.info.shape[1] != 3) {
		throw py::value_error("rotations must have shape (N, 3)");
	}

	_get()->data->set_rotations(view.span());
}

void PyInstancedMeshProxy::set_colors(py::object p_colors) {
	auto view = as_contiguous_float32(std::move(p_colors));

	if (view.info.ndim == 2 && view.info.shape[1] == 4) {
		_get()->data->set_colors_rgba(view.span());
	} else if (view.info.ndim == 2 && view.info.shape[1] == 3) {
		_get()->data->set_colors_rgb(view.span());
	} else {
		throw py::value_error("colors must have shape (N, 4) or (N, 3)");
	}
}

py::object PyInstancedMeshProxy::get_positions(const std::string& p_backend) {
	const uint32_t n = _get()->data->count();
	std::vector<float> buf(static_cast<size_t>(n) * 3, 0.0f);

	_get()->data->get_positions(buf);

	const std::array<py::ssize_t, 2> shape = { static_cast<py::ssize_t>(n), 3 };

	return make_float32_array(buf, shape, p_backend);
}

void PyInstancedMeshProxy::set_directions(py::object p_directions) {
	if (!p_directions || p_directions.is_none()) {
		_get()->data->set_directions({});
		return;
	}

	auto view = as_contiguous_float32(std::move(p_directions));
	if (view.info.ndim != 2 || view.info.shape[1] != 3) {
		throw py::value_error("directions must have shape (N, 3)");
	}

	_get()->data->set_directions(view.span());
}

void PyFieldPlaneProxy::set_values(py::object p_values) {
	auto view = as_contiguous_float32(std::move(p_values));
	if (view.info.ndim != 2) {
		throw py::value_error("field values must have shape (H, W)");
	}

	_get()->data->set_values(view.span(), static_cast<uint32_t>(view.info.shape[1]),
			static_cast<uint32_t>(view.info.shape[0]));
}

void PyFieldPlaneProxy::set_overlay(py::object p_overlay) {
	if (!p_overlay || p_overlay.is_none()) {
		_get()->data->clear_overlay();
		return;
	}

	auto view = as_contiguous_float32(std::move(p_overlay));
	if (view.info.ndim != 2) {
		throw py::value_error("field overlay must have shape (H, W)");
	}

	_get()->data->set_overlay(view.span(), static_cast<uint32_t>(view.info.shape[1]),
			static_cast<uint32_t>(view.info.shape[0]));
}

void PyLineBatchProxy::set_segments(py::object p_segments) {
	auto view = as_contiguous_float32(std::move(p_segments));

	if ((view.info.ndim == 2 && view.info.shape[1] == 3) ||
			(view.info.ndim == 3 && view.info.shape[1] == 2 && view.info.shape[2] == 3)) {
		_get()->data->set_segments(view.span());
	} else {
		throw py::value_error("segments must have shape (N, 3) or (M, 2, 3)");
	}
}

void PyLineBatchProxy::set_polyline(py::object p_points) {
	auto view = as_contiguous_float32(std::move(p_points));
	if (view.info.ndim != 2 || view.info.shape[1] != 3) {
		throw py::value_error("polyline points must have shape (N, 3)");
	}

	_get()->data->set_polyline(view.span());
}

void PyLineBatchProxy::set_colors(py::object p_colors) {
	auto view = as_contiguous_float32(std::move(p_colors));

	if (view.info.ndim == 2 && view.info.shape[1] == 4) {
		_get()->data->set_colors_rgba(view.span());
	} else if (view.info.ndim == 2 && view.info.shape[1] == 3) {
		_get()->data->set_colors_rgb(view.span());
	} else {
		throw py::value_error("line colors must have shape (N, 4) or (N, 3)");
	}
}

void bind_components(py::module_& m) {
	py::class_<AssetHandle>(m, "AssetHandle")
			.def(py::init<>())
			.def("is_valid", &AssetHandle::is_valid)
			.def("ref_count", &AssetHandle::ref_count)
			.def(py::self == py::self);

	m.attr("INVALID_ASSET_HANDLE") = INVALID_ASSET_HANDLE;

	py::class_<PyTransformProxy>(m, "Transform")
			.def(py::init<Registry&, Entity, bool>(), py::arg("registry"), py::arg("entity"),
					py::arg("should_assign") = false)
			.def_property("position", &PyTransformProxy::get_position,
					&PyTransformProxy::set_position, py::return_value_policy::reference_internal)
			.def_property("rotation", &PyTransformProxy::get_rotation,
					&PyTransformProxy::set_rotation, py::return_value_policy::reference_internal)
			.def_property("scale", &PyTransformProxy::get_scale, &PyTransformProxy::set_scale,
					py::return_value_policy::reference_internal)
			.def("translate", &PyTransformProxy::translate)
			.def("rotate", &PyTransformProxy::rotate)
			.def("get_forward", &PyTransformProxy::get_forward)
			.def("get_right", &PyTransformProxy::get_right)
			.def("get_up", &PyTransformProxy::get_up)
			.def("to_mat4", &PyTransformProxy::to_mat4);

	py::native_enum<PrimitiveType>(m, "PrimitiveType", "enum.Enum")
			.value("CUBE", PrimitiveType::CUBE)
			.value("PLANE", PrimitiveType::PLANE)
			.value("SPHERE", PrimitiveType::SPHERE)
			.value("ARROW", PrimitiveType::ARROW)
			.export_values()
			.finalize();

	py::native_enum<Colormap>(m, "Colormap", "enum.IntEnum")
			.value("RDBU", Colormap::RDBU)
			.value("INFERNO", Colormap::INFERNO)
			.value("VIRIDIS", Colormap::VIRIDIS)
			.value("MAGMA", Colormap::MAGMA)
			.value("CYAN_HOT", Colormap::CYAN_HOT)
			.value("GRAYSCALE", Colormap::GRAYSCALE)
			.finalize();

	py::class_<PyMeshProxy>(m, "MeshComponent")
			.def(py::init<Registry&, Entity, bool>(), py::arg("registry"), py::arg("entity"),
					py::arg("should_assign") = false)
			.def_property("primitive_type", &PyMeshProxy::get_primitive_type,
					&PyMeshProxy::set_primitive_type);

	py::class_<PyMaterialProxy>(m, "MaterialComponent")
			.def(py::init<Registry&, Entity, bool>(), py::arg("registry"), py::arg("entity"),
					py::arg("should_assign") = false)
			.def_property("base_color", &PyMaterialProxy::get_base_color,
					&PyMaterialProxy::set_base_color, py::return_value_policy::reference_internal)
			.def_property("diffuse_tex_id", &PyMaterialProxy::get_diffuse_tex_id,
					&PyMaterialProxy::set_diffuse_tex_id);

	py::native_enum<CameraProjection>(m, "CameraProjection", "enum.IntEnum")
			.value("ORTHOGRAPHIC", CameraProjection::ORTHOGRAPHIC)
			.value("PERSPECTIVE", CameraProjection::PERSPECTIVE)
			.export_values()
			.finalize();

	py::class_<PyCameraProxy>(m, "CameraComponent")
			.def(py::init<Registry&, Entity, bool>(), py::arg("registry"), py::arg("entity"),
					py::arg("should_assign") = false)
			.def_property(
					"projection", &PyCameraProxy::get_projection, &PyCameraProxy::set_projection)
			.def_property("enabled", &PyCameraProxy::get_enabled, &PyCameraProxy::set_enabled)
			.def_property("fov", &PyCameraProxy::get_fov, &PyCameraProxy::set_fov)
			.def_property(
					"zoom_level", &PyCameraProxy::get_zoom_level, &PyCameraProxy::set_zoom_level)
			.def_property("near_clip", &PyCameraProxy::get_near_clip, &PyCameraProxy::set_near_clip)
			.def_property("far_clip", &PyCameraProxy::get_far_clip, &PyCameraProxy::set_far_clip)
			.def_property("aspect_ratio", &PyCameraProxy::get_aspect_ratio,
					&PyCameraProxy::set_aspect_ratio);

	py::native_enum<LightType>(m, "LightType", "enum.IntEnum")
			.value("DIRECTIONAL", LightType::DIRECTIONAL)
			.value("POINT", LightType::POINT)
			.finalize();

	py::class_<PyLightProxy>(m, "LightComponent")
			.def(py::init<Registry&, Entity, bool>(), py::arg("registry"), py::arg("entity"),
					py::arg("should_assign") = false)
			.def_property("type", &PyLightProxy::get_type, &PyLightProxy::set_type)
			.def_property("color", &PyLightProxy::get_color, &PyLightProxy::set_color,
					py::return_value_policy::reference_internal)
			.def_property("intensity", &PyLightProxy::get_intensity, &PyLightProxy::set_intensity)
			.def_property("range", &PyLightProxy::get_range, &PyLightProxy::set_range)
			.def_property("enabled", &PyLightProxy::get_enabled, &PyLightProxy::set_enabled);

	py::native_enum<MotionType>(m, "MotionType", "enum.IntEnum")
			.value("DYNAMIC", MotionType::DYNAMIC)
			.value("KINEMATIC", MotionType::KINEMATIC)
			.value("STATIC", MotionType::STATIC)
			.finalize();

	py::class_<PyRigidbodyProxy>(m, "Rigidbody")
			.def(py::init<Registry&, Entity, bool>(), py::arg("registry"), py::arg("entity"),
					py::arg("should_assign") = false)
			.def_property("motion_type", &PyRigidbodyProxy::get_motion_type,
					&PyRigidbodyProxy::set_motion_type)
			.def_property("mass", &PyRigidbodyProxy::get_mass, &PyRigidbodyProxy::set_mass)
			.def_property("velocity", &PyRigidbodyProxy::get_velocity,
					&PyRigidbodyProxy::set_velocity, py::return_value_policy::reference_internal)
			.def_property("force_acc", &PyRigidbodyProxy::get_force_acc,
					&PyRigidbodyProxy::set_force_acc, py::return_value_policy::reference_internal)
			.def_property("linear_damping", &PyRigidbodyProxy::get_linear_damping,
					&PyRigidbodyProxy::set_linear_damping)
			.def_property("angular_velocity", &PyRigidbodyProxy::get_angular_velocity,
					&PyRigidbodyProxy::set_angular_velocity,
					py::return_value_policy::reference_internal)
			.def_property("torque_acc", &PyRigidbodyProxy::get_torque_acc,
					&PyRigidbodyProxy::set_torque_acc, py::return_value_policy::reference_internal)
			.def_property("angular_damping", &PyRigidbodyProxy::get_angular_damping,
					&PyRigidbodyProxy::set_angular_damping)
			.def_property("restitution", &PyRigidbodyProxy::get_restitution,
					&PyRigidbodyProxy::set_restitution)
			.def_property(
					"friction", &PyRigidbodyProxy::get_friction, &PyRigidbodyProxy::set_friction)
			.def_property("gravity_factor", &PyRigidbodyProxy::get_gravity_factor,
					&PyRigidbodyProxy::set_gravity_factor)
			.def_property(
					"is_static", &PyRigidbodyProxy::get_is_static, &PyRigidbodyProxy::set_is_static)
			.def_property("use_gravity", &PyRigidbodyProxy::get_use_gravity,
					&PyRigidbodyProxy::set_use_gravity)
			.def_property("allow_sleeping", &PyRigidbodyProxy::get_allow_sleeping,
					&PyRigidbodyProxy::set_allow_sleeping)
			.def_property(
					"use_ccd", &PyRigidbodyProxy::get_use_ccd, &PyRigidbodyProxy::set_use_ccd)
			.def_property("lock_position_x", &PyRigidbodyProxy::get_lock_position_x,
					&PyRigidbodyProxy::set_lock_position_x)
			.def_property("lock_position_y", &PyRigidbodyProxy::get_lock_position_y,
					&PyRigidbodyProxy::set_lock_position_y)
			.def_property("lock_position_z", &PyRigidbodyProxy::get_lock_position_z,
					&PyRigidbodyProxy::set_lock_position_z)
			.def_property("lock_rotation_x", &PyRigidbodyProxy::get_lock_rotation_x,
					&PyRigidbodyProxy::set_lock_rotation_x)
			.def_property("lock_rotation_y", &PyRigidbodyProxy::get_lock_rotation_y,
					&PyRigidbodyProxy::set_lock_rotation_y)
			.def_property("lock_rotation_z", &PyRigidbodyProxy::get_lock_rotation_z,
					&PyRigidbodyProxy::set_lock_rotation_z)
			.def("get_inverse_mass", &PyRigidbodyProxy::get_inverse_mass)
			.def("add_force", &PyRigidbodyProxy::add_force)
			.def("add_force_at_position", &PyRigidbodyProxy::add_force_at_position)
			.def("add_impulse", &PyRigidbodyProxy::add_impulse)
			.def("add_impulse_at_position", &PyRigidbodyProxy::add_impulse_at_position)
			.def("add_torque", &PyRigidbodyProxy::add_torque)
			.def("add_angular_impulse", &PyRigidbodyProxy::add_angular_impulse);

	py::native_enum<ColliderType>(m, "ColliderType", "enum.IntEnum")
			.value("SPHERE", ColliderType::SPHERE)
			.value("BOX", ColliderType::BOX)
			.value("PLANE", ColliderType::PLANE)
			.value("CAPSULE", ColliderType::CAPSULE)
			.value("CYLINDER", ColliderType::CYLINDER)
			.finalize();

	py::class_<PyColliderProxy>(m, "Collider")
			.def(py::init<Registry&, Entity, bool>(), py::arg("registry"), py::arg("entity"),
					py::arg("should_assign") = false)
			.def_property("type", &PyColliderProxy::get_type, &PyColliderProxy::set_type)
			.def_property("offset", &PyColliderProxy::get_offset, &PyColliderProxy::set_offset,
					py::return_value_policy::reference_internal)
			.def_property("radius", &PyColliderProxy::get_radius, &PyColliderProxy::set_radius)
			.def_property("half_height", &PyColliderProxy::get_half_height,
					&PyColliderProxy::set_half_height)
			.def_property("half_extents", &PyColliderProxy::get_half_extents,
					&PyColliderProxy::set_half_extents, py::return_value_policy::reference_internal)
			.def_property("plane_normal", &PyColliderProxy::get_plane_normal,
					&PyColliderProxy::set_plane_normal, py::return_value_policy::reference_internal)
			.def_property("plane_distance", &PyColliderProxy::get_plane_distance,
					&PyColliderProxy::set_plane_distance)
			.def_property("is_trigger", &PyColliderProxy::get_is_trigger,
					&PyColliderProxy::set_is_trigger);

	// Component-suffixed aliases for consistent naming
	m.attr("TransformComponent") = m.attr("Transform");
	m.attr("RigidbodyComponent") = m.attr("Rigidbody");
	m.attr("ColliderComponent") = m.attr("Collider");

	py::class_<PyInstancedMeshProxy>(m, "InstancedMeshComponent")
			.def(py::init<Registry&, Entity, bool>(), py::arg("registry"), py::arg("entity"),
					py::arg("should_assign") = false)
			.def_property("primitive_type", &PyInstancedMeshProxy::get_primitive_type,
					&PyInstancedMeshProxy::set_primitive_type)
			.def_property_readonly("count", &PyInstancedMeshProxy::get_count)
			.def("set_positions", &PyInstancedMeshProxy::set_positions, py::arg("positions"))
			.def("get_positions", &PyInstancedMeshProxy::get_positions, py::arg("backend") = "")
			.def("set_transforms", &PyInstancedMeshProxy::set_transforms, py::arg("transforms"))
			.def("set_scales", &PyInstancedMeshProxy::set_scales, py::arg("scales"))
			.def("set_rotations", &PyInstancedMeshProxy::set_rotations, py::arg("rotations"))
			.def("set_directions", &PyInstancedMeshProxy::set_directions, py::arg("directions"))
			.def("set_colors", &PyInstancedMeshProxy::set_colors, py::arg("colors"));

	py::class_<PyFieldPlaneProxy>(m, "FieldPlaneComponent")
			.def(py::init<Registry&, Entity, bool>(), py::arg("registry"), py::arg("entity"),
					py::arg("should_assign") = false)
			.def_property("size", &PyFieldPlaneProxy::get_size, &PyFieldPlaneProxy::set_size,
					py::return_value_policy::reference_internal)
			.def_property(
					"colormap", &PyFieldPlaneProxy::get_colormap, &PyFieldPlaneProxy::set_colormap)
			.def_property("vmin", &PyFieldPlaneProxy::get_vmin, &PyFieldPlaneProxy::set_vmin)
			.def_property("vmax", &PyFieldPlaneProxy::get_vmax, &PyFieldPlaneProxy::set_vmax)
			.def_property(
					"opacity", &PyFieldPlaneProxy::get_opacity, &PyFieldPlaneProxy::set_opacity)
			.def_property(
					"additive", &PyFieldPlaneProxy::get_additive, &PyFieldPlaneProxy::set_additive)
			.def_property("overlay_color", &PyFieldPlaneProxy::get_overlay_color,
					&PyFieldPlaneProxy::set_overlay_color,
					py::return_value_policy::reference_internal)
			.def_property("overlay_threshold", &PyFieldPlaneProxy::get_overlay_threshold,
					&PyFieldPlaneProxy::set_overlay_threshold)
			.def_property_readonly("width", &PyFieldPlaneProxy::get_width)
			.def_property_readonly("height", &PyFieldPlaneProxy::get_height)
			.def("set_values", &PyFieldPlaneProxy::set_values, py::arg("values"))
			.def("set_overlay", &PyFieldPlaneProxy::set_overlay, py::arg("overlay"))
			.def("clear_overlay", &PyFieldPlaneProxy::clear_overlay);

	py::class_<PyLineBatchProxy>(m, "LineBatchComponent")
			.def(py::init<Registry&, Entity, bool>(), py::arg("registry"), py::arg("entity"),
					py::arg("should_assign") = false)
			.def_property(
					"additive", &PyLineBatchProxy::get_additive, &PyLineBatchProxy::set_additive)
			.def_property_readonly("vertex_count", &PyLineBatchProxy::get_vertex_count)
			.def("set_segments", &PyLineBatchProxy::set_segments, py::arg("segments"))
			.def("set_polyline", &PyLineBatchProxy::set_polyline, py::arg("points"))
			.def("set_colors", &PyLineBatchProxy::set_colors, py::arg("colors"))
			.def("set_color", &PyLineBatchProxy::set_color, py::arg("color"))
			.def("clear", &PyLineBatchProxy::clear);
}

} // namespace glsim
