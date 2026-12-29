#pragma once

#include "asset/asset_registry.h"
#include "core/components.h"
#include "core/registry.h"
#include "core/transform.h"
#include "gpukit/color.h"
#include "gpukit/matrix.h"
#include "gpukit/vector.h"
#include "physics/collider.h"
#include "physics/rigidbody.h"

#include <pybind11/pybind11.h>

#include <cstdint>
#include <format>
#include <stdexcept>
#include <string>

namespace glsim {

namespace py = pybind11;

class PyTransformProxy {
public:
	PyTransformProxy(Registry& p_registry, Entity p_entity, bool p_should_assign = false) :
			registry(&p_registry), entity(p_entity) {
		if (!registry->has<Transform>(entity)) {
			if (p_should_assign) {
				registry->assign<Transform>(entity);
			} else {
				throw std::runtime_error(std::format(
						"Entity with id {} does not own a Transform", (uint64_t)p_entity));
			}
		}
	}

	gpukit::Vec3f& get_position() { return _get()->position; }
	void set_position(const gpukit::Vec3f& p_position) { _get()->position = p_position; }

	gpukit::Vec3f& get_rotation() { return _get()->rotation; }
	void set_rotation(const gpukit::Vec3f& p_rotation) { _get()->rotation = p_rotation; }

	gpukit::Vec3f& get_scale() { return _get()->scale; }
	void set_scale(const gpukit::Vec3f& p_scale) { _get()->scale = p_scale; }

	void translate(const gpukit::Vec3f& p_translation) { _get()->translate(p_translation); }

	void rotate(float p_angle, const gpukit::Vec3f& p_axis) { _get()->rotate(p_angle, p_axis); }

	gpukit::Vec3f get_forward() { return _get()->get_forward(); }
	gpukit::Vec3f get_right() { return _get()->get_right(); }
	gpukit::Vec3f get_up() { return _get()->get_up(); }
	gpukit::Mat4 to_mat4() { return _get()->to_mat4(); }

private:
	Transform* _get() { return registry->get<Transform>(entity); }

	Registry* registry;
	Entity entity;
};

class PyMeshProxy {
public:
	PyMeshProxy(Registry& p_registry, Entity p_entity, bool p_should_assign = false) :
			registry(&p_registry), entity(p_entity) {
		if (!registry->has<MeshComponent>(entity)) {
			if (p_should_assign) {
				registry->assign<MeshComponent>(entity);
			} else {
				throw std::runtime_error(std::format(
						"Entity with id {} does not own a MeshComponent", (uint64_t)p_entity));
			}
		}
	}

	PrimitiveType get_primitive_type() { return registry->get<MeshComponent>(entity)->type; }

	void set_primitive_type(PrimitiveType p_type) {
		registry->get<MeshComponent>(entity)->type = p_type;
	}

private:
	Registry* registry;
	Entity entity;
};

class PyMaterialProxy {
public:
	PyMaterialProxy(Registry& p_registry, Entity p_entity, bool p_should_assign = false) :
			registry(&p_registry), entity(p_entity) {
		if (!registry->has<MaterialComponent>(entity)) {
			if (p_should_assign) {
				registry->assign<MaterialComponent>(entity);
			} else {
				throw std::runtime_error(std::format(
						"Entity with id {} does not own a MaterialComponent", (uint64_t)p_entity));
			}
		}
	}

	gpukit::Color& get_base_color() { return _get()->base_color; }
	void set_base_color(const gpukit::Color& p_color) { _get()->base_color = p_color; }

	AssetHandle get_diffuse_tex_id() { return _get()->diffuse_tex_id; }
	void set_diffuse_tex_id(const AssetHandle& p_handle) { _get()->diffuse_tex_id = p_handle; }

private:
	MaterialComponent* _get() { return registry->get<MaterialComponent>(entity); }

	Registry* registry;
	Entity entity;
};

class PyCameraProxy {
public:
	PyCameraProxy(Registry& p_registry, Entity p_entity, bool p_should_assign = false) :
			registry(&p_registry), entity(p_entity) {
		if (!registry->has<CameraComponent>(entity)) {
			if (p_should_assign) {
				registry->assign<CameraComponent>(entity);
			} else {
				throw std::runtime_error(std::format(
						"Entity with id {} does not own a CameraComponent", (uint64_t)p_entity));
			}
		}
	}

	CameraProjection get_projection() { return _get()->projection; }
	void set_projection(CameraProjection p_proj) { _get()->projection = p_proj; }

	bool get_enabled() { return _get()->enabled; }
	void set_enabled(bool p_enabled) { _get()->enabled = p_enabled; }

	float get_fov() { return _get()->persp.fov; }
	void set_fov(float p_fov) { _get()->persp.fov = p_fov; }

	float get_zoom_level() { return _get()->ortho.zoom_level; }
	void set_zoom_level(float p_zoom) { _get()->ortho.zoom_level = p_zoom; }

	float get_near_clip() {
		auto* c = _get();
		return c->projection == CameraProjection::ORTHOGRAPHIC ? c->ortho.near_clip
															   : c->persp.near_clip;
	}
	void set_near_clip(float p_near) {
		auto* c = _get();
		c->persp.near_clip = p_near;
		c->ortho.near_clip = p_near;
	}

	float get_far_clip() {
		auto* c = _get();
		return c->projection == CameraProjection::ORTHOGRAPHIC ? c->ortho.far_clip
															   : c->persp.far_clip;
	}
	void set_far_clip(float p_far) {
		auto* c = _get();
		c->persp.far_clip = p_far;
		c->ortho.far_clip = p_far;
	}

	float get_aspect_ratio() {
		auto* c = _get();
		return c->projection == CameraProjection::ORTHOGRAPHIC ? c->ortho.aspect_ratio
															   : c->persp.aspect_ratio;
	}
	void set_aspect_ratio(float p_aspect) {
		auto* c = _get();
		c->persp.aspect_ratio = p_aspect;
		c->ortho.aspect_ratio = p_aspect;
	}

private:
	CameraComponent* _get() { return registry->get<CameraComponent>(entity); }

	Registry* registry;
	Entity entity;
};

class PyLightProxy {
public:
	PyLightProxy(Registry& p_registry, Entity p_entity, bool p_should_assign = false) :
			registry(&p_registry), entity(p_entity) {
		if (!registry->has<LightComponent>(entity)) {
			if (p_should_assign) {
				registry->assign<LightComponent>(entity);
			} else {
				throw std::runtime_error(std::format(
						"Entity with id {} does not own a LightComponent", (uint64_t)p_entity));
			}
		}
	}

	LightType get_type() { return _get()->type; }
	void set_type(LightType p_type) { _get()->type = p_type; }

	gpukit::Color& get_color() { return _get()->color; }
	void set_color(const gpukit::Color& p_color) { _get()->color = p_color; }

	float get_intensity() { return _get()->intensity; }
	void set_intensity(float p_intensity) { _get()->intensity = p_intensity; }

	float get_range() { return _get()->range; }
	void set_range(float p_range) { _get()->range = p_range; }

	bool get_enabled() { return _get()->enabled; }
	void set_enabled(bool p_enabled) { _get()->enabled = p_enabled; }

private:
	LightComponent* _get() { return registry->get<LightComponent>(entity); }

	Registry* registry;
	Entity entity;
};

class PyRigidbodyProxy {
public:
	PyRigidbodyProxy(Registry& p_registry, Entity p_entity, bool p_should_assign = false) :
			registry(&p_registry), entity(p_entity) {
		if (!registry->has<Rigidbody>(entity)) {
			if (p_should_assign) {
				registry->assign<Rigidbody>(entity);
			} else {
				throw std::runtime_error(std::format(
						"Entity with id {} does not own a Rigidbody", (uint64_t)p_entity));
			}
		}
	}

	MotionType get_motion_type() { return _get()->motion_type; }
	void set_motion_type(MotionType p_type) { _get()->motion_type = p_type; }

	float get_mass() { return _get()->mass; }
	void set_mass(float p_mass) { _get()->mass = p_mass; }

	gpukit::Vec3f& get_velocity() { return _get()->velocity; }
	void set_velocity(const gpukit::Vec3f& p_velocity) { _get()->velocity = p_velocity; }

	gpukit::Vec3f& get_force_acc() { return _get()->force_acc; }
	void set_force_acc(const gpukit::Vec3f& p_force_acc) { _get()->force_acc = p_force_acc; }

	float get_linear_damping() { return _get()->linear_damping; }
	void set_linear_damping(float p_linear_damping) { _get()->linear_damping = p_linear_damping; }

	gpukit::Vec3f& get_angular_velocity() { return _get()->angular_velocity; }
	void set_angular_velocity(const gpukit::Vec3f& p_v) { _get()->angular_velocity = p_v; }

	gpukit::Vec3f& get_torque_acc() { return _get()->torque_acc; }
	void set_torque_acc(const gpukit::Vec3f& p_t) { _get()->torque_acc = p_t; }

	float get_angular_damping() { return _get()->angular_damping; }
	void set_angular_damping(float p_d) { _get()->angular_damping = p_d; }

	float get_restitution() { return _get()->restitution; }
	void set_restitution(float p_r) { _get()->restitution = p_r; }

	float get_friction() { return _get()->friction; }
	void set_friction(float p_f) { _get()->friction = p_f; }

	float get_gravity_factor() { return _get()->gravity_factor; }
	void set_gravity_factor(float p_g) { _get()->gravity_factor = p_g; }

	bool get_is_static() { return _get()->is_static; }
	void set_is_static(bool p_is_static) { _get()->is_static = p_is_static; }

	bool get_use_gravity() { return _get()->use_gravity; }
	void set_use_gravity(bool p_use_gravity) { _get()->use_gravity = p_use_gravity; }

	bool get_allow_sleeping() { return _get()->allow_sleeping; }
	void set_allow_sleeping(bool p_allow) { _get()->allow_sleeping = p_allow; }

	bool get_use_ccd() { return _get()->use_ccd; }
	void set_use_ccd(bool p_ccd) { _get()->use_ccd = p_ccd; }

	bool get_lock_position_x() { return _get()->lock_position_x; }
	void set_lock_position_x(bool p_v) { _get()->lock_position_x = p_v; }
	bool get_lock_position_y() { return _get()->lock_position_y; }
	void set_lock_position_y(bool p_v) { _get()->lock_position_y = p_v; }
	bool get_lock_position_z() { return _get()->lock_position_z; }
	void set_lock_position_z(bool p_v) { _get()->lock_position_z = p_v; }

	bool get_lock_rotation_x() { return _get()->lock_rotation_x; }
	void set_lock_rotation_x(bool p_v) { _get()->lock_rotation_x = p_v; }
	bool get_lock_rotation_y() { return _get()->lock_rotation_y; }
	void set_lock_rotation_y(bool p_v) { _get()->lock_rotation_y = p_v; }
	bool get_lock_rotation_z() { return _get()->lock_rotation_z; }
	void set_lock_rotation_z(bool p_v) { _get()->lock_rotation_z = p_v; }

	float get_inverse_mass() { return _get()->get_inverse_mass(); }
	void add_force(const gpukit::Vec3f& p_force) { _get()->add_force(p_force); }
	void add_force_at_position(const gpukit::Vec3f& p_force, const gpukit::Vec3f& p_point) {
		_get()->add_force_at_position(p_force, p_point);
	}
	void add_impulse(const gpukit::Vec3f& p_impulse) { _get()->add_impulse(p_impulse); }
	void add_impulse_at_position(const gpukit::Vec3f& p_impulse, const gpukit::Vec3f& p_point) {
		_get()->add_impulse_at_position(p_impulse, p_point);
	}
	void add_torque(const gpukit::Vec3f& p_torque) { _get()->add_torque(p_torque); }
	void add_angular_impulse(const gpukit::Vec3f& p_impulse) {
		_get()->add_angular_impulse(p_impulse);
	}

private:
	Rigidbody* _get() { return registry->get<Rigidbody>(entity); }

	Registry* registry;
	Entity entity;
};

class PyColliderProxy {
public:
	PyColliderProxy(Registry& p_registry, Entity p_entity, bool p_should_assign = false) :
			registry(&p_registry), entity(p_entity) {
		if (!registry->has<Collider>(entity)) {
			if (p_should_assign) {
				registry->assign<Collider>(entity);
			} else {
				throw std::runtime_error(std::format(
						"Entity with id {} does not own a Collider", (uint64_t)p_entity));
			}
		}
	}

	ColliderType get_type() { return _get()->type; }
	void set_type(ColliderType p_type) { _get()->type = p_type; }

	gpukit::Vec3f& get_offset() { return _get()->offset; }
	void set_offset(const gpukit::Vec3f& p_offset) { _get()->offset = p_offset; }

	float get_radius() { return _get()->radius; }
	void set_radius(float p_radius) { _get()->radius = p_radius; }

	float get_half_height() { return _get()->half_height; }
	void set_half_height(float p_half_height) { _get()->half_height = p_half_height; }

	gpukit::Vec3f& get_half_extents() { return _get()->half_extents; }
	void set_half_extents(const gpukit::Vec3f& p_extents) { _get()->half_extents = p_extents; }

	gpukit::Vec3f& get_plane_normal() { return _get()->plane_normal; }
	void set_plane_normal(const gpukit::Vec3f& p_normal) { _get()->plane_normal = p_normal; }

	float get_plane_distance() { return _get()->plane_distance; }
	void set_plane_distance(float p_dist) { _get()->plane_distance = p_dist; }

	bool get_is_trigger() { return _get()->is_trigger; }
	void set_is_trigger(bool p_trigger) { _get()->is_trigger = p_trigger; }

private:
	Collider* _get() { return registry->get<Collider>(entity); }

	Registry* registry;
	Entity entity;
};

class PyInstancedMeshProxy {
public:
	PyInstancedMeshProxy(Registry& p_registry, Entity p_entity, bool p_should_assign = false) :
			registry(&p_registry), entity(p_entity) {
		if (!registry->has<InstancedMeshComponent>(entity)) {
			if (p_should_assign) {
				registry->assign<InstancedMeshComponent>(entity);
			} else {
				throw std::runtime_error(
						std::format("Entity with id {} does not own an InstancedMeshComponent",
								(uint64_t)p_entity));
			}
		}
	}

	PrimitiveType get_primitive_type() { return _get()->type; }
	void set_primitive_type(PrimitiveType p_type) { _get()->type = p_type; }

	uint32_t get_count() { return _get()->data->count(); }

	void set_positions(py::object p_positions);
	void set_transforms(py::object p_transforms);
	void set_scales(py::object p_scales);
	void set_rotations(py::object p_rotations);
	void set_directions(py::object p_directions);
	void set_colors(py::object p_colors);
	py::object get_positions(const std::string& p_backend = "");

private:
	InstancedMeshComponent* _get() { return registry->get<InstancedMeshComponent>(entity); }

	Registry* registry;
	Entity entity;
};

class PyFieldPlaneProxy {
public:
	PyFieldPlaneProxy(Registry& p_registry, Entity p_entity, bool p_should_assign = false) :
			registry(&p_registry), entity(p_entity) {
		if (!registry->has<FieldPlaneComponent>(entity)) {
			if (p_should_assign) {
				registry->assign<FieldPlaneComponent>(entity);
			} else {
				throw std::runtime_error(
						std::format("Entity with id {} does not own a FieldPlaneComponent",
								(uint64_t)p_entity));
			}
		}
	}

	gpukit::Vec2f& get_size() { return _get()->size; }
	void set_size(const gpukit::Vec2f& p_size) { _get()->size = p_size; }

	Colormap get_colormap() { return _get()->colormap; }
	void set_colormap(Colormap p_cm) { _get()->colormap = p_cm; }

	float get_vmin() { return _get()->vmin; }
	void set_vmin(float p_v) { _get()->vmin = p_v; }

	float get_vmax() { return _get()->vmax; }
	void set_vmax(float p_v) { _get()->vmax = p_v; }

	float get_opacity() { return _get()->opacity; }
	void set_opacity(float p_o) { _get()->opacity = p_o; }

	bool get_additive() { return _get()->additive; }
	void set_additive(bool p_a) { _get()->additive = p_a; }

	gpukit::Color& get_overlay_color() { return _get()->overlay_color; }
	void set_overlay_color(const gpukit::Color& p_c) { _get()->overlay_color = p_c; }

	float get_overlay_threshold() { return _get()->overlay_threshold; }
	void set_overlay_threshold(float p_t) { _get()->overlay_threshold = p_t; }

	uint32_t get_width() { return _get()->data->width(); }
	uint32_t get_height() { return _get()->data->height(); }

	void set_values(py::object p_values);
	void set_overlay(py::object p_overlay);
	void clear_overlay() { _get()->data->clear_overlay(); }

private:
	FieldPlaneComponent* _get() { return registry->get<FieldPlaneComponent>(entity); }

	Registry* registry;
	Entity entity;
};

class PyLineBatchProxy {
public:
	PyLineBatchProxy(Registry& p_registry, Entity p_entity, bool p_should_assign = false) :
			registry(&p_registry), entity(p_entity) {
		if (!registry->has<LineBatchComponent>(entity)) {
			if (p_should_assign) {
				registry->assign<LineBatchComponent>(entity);
			} else {
				throw std::runtime_error(std::format(
						"Entity with id {} does not own a LineBatchComponent", (uint64_t)p_entity));
			}
		}
	}

	bool get_additive() { return _get()->additive; }
	void set_additive(bool p_a) { _get()->additive = p_a; }
	uint32_t get_vertex_count() { return _get()->data->vertex_count(); }

	void set_segments(py::object p_segments);
	void set_polyline(py::object p_points);
	void set_colors(py::object p_colors);
	void set_color(const gpukit::Color& p_color) { _get()->data->set_color_uniform(p_color); }
	void clear() { _get()->data->clear(); }

private:
	LineBatchComponent* _get() { return registry->get<LineBatchComponent>(entity); }

	Registry* registry;
	Entity entity;
};

} // namespace glsim
