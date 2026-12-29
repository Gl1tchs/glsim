#include <pybind11/native_enum.h>
#include <pybind11/operators.h>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/trampoline_self_life_support.h>

#include "asset/asset_manager.h"
#include "asset/asset_registry.h"
#include "core/components.h"
#include "core/event_system.h"
#include "core/gpu_context.h"
#include "core/input.h"
#include "core/log.h"
#include "core/registry.h"
#include "core/system.h"
#include "core/timer.h"
#include "core/transform.h"
#include "core/world.h"
#include "gpukit/color.h"
#include "gpukit/matrix.h"
#include "gpukit/vector.h"
#include "graphics/rendering_system.h"
#include "graphics/texture.h"
#include "graphics/window.h"
#include "physics/collider.h"
#include "physics/physics_system.h"
#include "physics/rigidbody.h"

namespace glsim {

namespace py = pybind11;

// Trampoline for System to allow Python overriding
class PySystem : public System, public py::trampoline_self_life_support {
public:
	using System::System;

	void on_init(Registry& p_registry) override {
		py::gil_scoped_acquire gil;
		py::function override = py::get_override(static_cast<const System*>(this), "on_init");
		if (override) {
			override(py::cast(&p_registry, py::return_value_policy::reference));
		} else {
			System::on_init(p_registry);
		}
	}
	void on_update(Registry& p_registry, float p_dt) override {
		py::gil_scoped_acquire gil;
		py::function override = py::get_override(static_cast<const System*>(this), "on_update");
		if (override) {
			override(py::cast(&p_registry, py::return_value_policy::reference), p_dt);
		} else {
			System::on_update(p_registry, p_dt);
		}
	}
	void on_destroy(Registry& p_registry) override {
		py::gil_scoped_acquire gil;
		py::function override = py::get_override(static_cast<const System*>(this), "on_destroy");
		if (override) {
			override(py::cast(&p_registry, py::return_value_policy::reference));
		} else {
			System::on_destroy(p_registry);
		}
	}
};

// Internal Event Enum for Python mapping
enum class PyEventType {
	WINDOW_RESIZE,
	WINDOW_CLOSE,
	WINDOW_MINIMIZE,
	KEY_PRESS,
	KEY_RELEASE,
	KEY_TYPE,
	MOUSE_MOVE,
	MOUSE_SCROLL,
	MOUSE_PRESS,
	MOUSE_RELEASE,
};

// Helper logic for Event Subscription (GIL management)
static std::vector<std::pair<PyEventType, event::SubscriptionId>> s_py_event_subscriptions;

event::SubscriptionId _py_subscribe_event(PyEventType p_type, py::object p_func) {
	if (!p_func || p_func.is_none()) {
		return 0;
	}

	auto py_callback =
			std::shared_ptr<py::object>(new py::object(std::move(p_func)), [](py::object* ptr) {
				if (Py_IsInitialized()) {
					py::gil_scoped_acquire acquire;
					delete ptr;
				}
			});

	auto cxx_wrapper = [py_callback](const auto& event_data) {
		if (!Py_IsInitialized()) {
			return;
		}
		py::gil_scoped_acquire acquire;
		if (*py_callback && !py_callback->is_none()) {
			try {
				(*py_callback)(event_data);
			} catch (const py::error_already_set& e) {
				GL_LOG_ERROR("Python event callback failed: {}", e.what());
			}
		}
	};

	event::SubscriptionId id = 0;
	switch (p_type) {
		case PyEventType::WINDOW_RESIZE:
			id = event::subscribe<WindowResizeEvent>(cxx_wrapper);
			break;
		case PyEventType::WINDOW_CLOSE:
			id = event::subscribe<WindowCloseEvent>(cxx_wrapper);
			break;
		case PyEventType::WINDOW_MINIMIZE:
			id = event::subscribe<WindowMinimizeEvent>(cxx_wrapper);
			break;
		case PyEventType::KEY_PRESS:
			id = event::subscribe<KeyPressEvent>(cxx_wrapper);
			break;
		case PyEventType::KEY_RELEASE:
			id = event::subscribe<KeyReleaseEvent>(cxx_wrapper);
			break;
		case PyEventType::KEY_TYPE:
			id = event::subscribe<KeyTypeEvent>(cxx_wrapper);
			break;
		case PyEventType::MOUSE_MOVE:
			id = event::subscribe<MouseMoveEvent>(cxx_wrapper);
			break;
		case PyEventType::MOUSE_SCROLL:
			id = event::subscribe<MouseScrollEvent>(cxx_wrapper);
			break;
		case PyEventType::MOUSE_PRESS:
			id = event::subscribe<MousePressEvent>(cxx_wrapper);
			break;
		case PyEventType::MOUSE_RELEASE:
			id = event::subscribe<MouseReleaseEvent>(cxx_wrapper);
			break;
	}

	if (id != 0) {
		s_py_event_subscriptions.emplace_back(p_type, id);
	}
	return id;
}

void _py_unsubscribe_event(PyEventType p_type) {
	switch (p_type) {
		case PyEventType::WINDOW_RESIZE:
			event::unsubscribe<WindowResizeEvent>();
			break;
		case PyEventType::WINDOW_CLOSE:
			event::unsubscribe<WindowCloseEvent>();
			break;
		case PyEventType::WINDOW_MINIMIZE:
			event::unsubscribe<WindowMinimizeEvent>();
			break;
		case PyEventType::KEY_PRESS:
			event::unsubscribe<KeyPressEvent>();
			break;
		case PyEventType::KEY_RELEASE:
			event::unsubscribe<KeyReleaseEvent>();
			break;
		case PyEventType::KEY_TYPE:
			event::unsubscribe<KeyTypeEvent>();
			break;
		case PyEventType::MOUSE_MOVE:
			event::unsubscribe<MouseMoveEvent>();
			break;
		case PyEventType::MOUSE_SCROLL:
			event::unsubscribe<MouseScrollEvent>();
			break;
		case PyEventType::MOUSE_PRESS:
			event::unsubscribe<MousePressEvent>();
			break;
		case PyEventType::MOUSE_RELEASE:
			event::unsubscribe<MouseReleaseEvent>();
			break;
	}
}

void _py_unsubscribe_event_by_id(PyEventType p_type, event::SubscriptionId p_id) {
	switch (p_type) {
		case PyEventType::WINDOW_RESIZE:
			event::unsubscribe<WindowResizeEvent>(p_id);
			break;
		case PyEventType::WINDOW_CLOSE:
			event::unsubscribe<WindowCloseEvent>(p_id);
			break;
		case PyEventType::WINDOW_MINIMIZE:
			event::unsubscribe<WindowMinimizeEvent>(p_id);
			break;
		case PyEventType::KEY_PRESS:
			event::unsubscribe<KeyPressEvent>(p_id);
			break;
		case PyEventType::KEY_RELEASE:
			event::unsubscribe<KeyReleaseEvent>(p_id);
			break;
		case PyEventType::KEY_TYPE:
			event::unsubscribe<KeyTypeEvent>(p_id);
			break;
		case PyEventType::MOUSE_MOVE:
			event::unsubscribe<MouseMoveEvent>(p_id);
			break;
		case PyEventType::MOUSE_SCROLL:
			event::unsubscribe<MouseScrollEvent>(p_id);
			break;
		case PyEventType::MOUSE_PRESS:
			event::unsubscribe<MousePressEvent>(p_id);
			break;
		case PyEventType::MOUSE_RELEASE:
			event::unsubscribe<MouseReleaseEvent>(p_id);
			break;
	}
}

static void _bind_math(py::module_& m) {
	py::class_<gpukit::Vec2u>(m, "Vec2u")
			.def(py::init<>())
			.def(py::init<uint32_t>())
			.def(py::init<uint32_t, uint32_t>())
			.def_readwrite("x", &gpukit::Vec2u::x)
			.def_readwrite("y", &gpukit::Vec2u::y)
			.def(py::self + py::self)
			.def(py::self - py::self)
			.def(py::self * uint32_t())
			.def(py::self == py::self)
			.def("__repr__",
					[](const gpukit::Vec2u& v) { return std::format("Vec2u({}, {})", v.x, v.y); })
			.def_static("zero", &gpukit::Vec2u::zero)
			.def_static("one", &gpukit::Vec2u::one);

	py::class_<gpukit::Vec2f>(m, "Vec2f")
			.def(py::init<>())
			.def(py::init<float>())
			.def(py::init<float, float>())
			.def_readwrite("x", &gpukit::Vec2f::x)
			.def_readwrite("y", &gpukit::Vec2f::y)
			.def("dot", &gpukit::Vec2f::dot)
			.def("length", &gpukit::Vec2f::length)
			.def("length_sq", &gpukit::Vec2f::length_sq)
			.def("normalize", &gpukit::Vec2f::normalize)
			.def(-py::self)
			.def(py::self + py::self)
			.def(py::self - py::self)
			.def(py::self * float())
			.def(py::self / float())
			.def(py::self == py::self)
			.def("__repr__",
					[](const gpukit::Vec2f& v) { return std::format("Vec2f({}, {})", v.x, v.y); })
			.def_static("zero", &gpukit::Vec2f::zero)
			.def_static("one", &gpukit::Vec2f::one)
			.def_static("right", &gpukit::Vec2f::right)
			.def_static("up", &gpukit::Vec2f::up);

	py::class_<gpukit::Vec3u>(m, "Vec3u")
			.def(py::init<>())
			.def(py::init<uint32_t>())
			.def(py::init<uint32_t, uint32_t, uint32_t>())
			.def_readwrite("x", &gpukit::Vec3u::x)
			.def_readwrite("y", &gpukit::Vec3u::y)
			.def_readwrite("z", &gpukit::Vec3u::z)
			.def(py::self + py::self)
			.def(py::self - py::self)
			.def(py::self * uint32_t())
			.def(py::self == py::self)
			.def("__repr__",
					[](const gpukit::Vec3u& v) {
						return std::format("Vec3u({}, {}, {})", v.x, v.y, v.z);
					})
			.def_static("zero", &gpukit::Vec3u::zero)
			.def_static("one", &gpukit::Vec3u::one);

	py::class_<gpukit::Vec3f>(m, "Vec3f")
			.def(py::init<>())
			.def(py::init<float>())
			.def(py::init<float, float, float>())
			.def_readwrite("x", &gpukit::Vec3f::x)
			.def_readwrite("y", &gpukit::Vec3f::y)
			.def_readwrite("z", &gpukit::Vec3f::z)
			.def("dot", &gpukit::Vec3f::dot)
			.def("cross", &gpukit::Vec3f::cross)
			.def("length", &gpukit::Vec3f::length)
			.def("length_sq", &gpukit::Vec3f::length_sq)
			.def("normalize", &gpukit::Vec3f::normalize)
			.def(-py::self)
			.def(py::self + py::self)
			.def(py::self - py::self)
			.def(py::self * float())
			.def(py::self / float())
			.def(py::self == py::self)
			.def("__repr__",
					[](const gpukit::Vec3f& v) {
						return std::format("Vec3f({}, {}, {})", v.x, v.y, v.z);
					})
			.def_static("zero", &gpukit::Vec3f::zero)
			.def_static("one", &gpukit::Vec3f::one)
			.def_static("right", &gpukit::Vec3f::right)
			.def_static("up", &gpukit::Vec3f::up)
			.def_static("forward", &gpukit::Vec3f::forward);

	py::class_<gpukit::Vec4f>(m, "Vec4f")
			.def(py::init<>())
			.def(py::init<float>())
			.def(py::init<float, float, float, float>())
			.def_readwrite("x", &gpukit::Vec4f::x)
			.def_readwrite("y", &gpukit::Vec4f::y)
			.def_readwrite("z", &gpukit::Vec4f::z)
			.def_readwrite("w", &gpukit::Vec4f::w)
			.def("dot", &gpukit::Vec4f::dot)
			.def("length", &gpukit::Vec4f::length)
			.def("length_sq", &gpukit::Vec4f::length_sq)
			.def("normalize", &gpukit::Vec4f::normalize)
			.def(-py::self)
			.def(py::self + py::self)
			.def(py::self - py::self)
			.def(py::self * float())
			.def(py::self / float())
			.def(py::self == py::self)
			.def("__repr__",
					[](const gpukit::Vec4f& v) {
						return std::format("Vec4f({}, {}, {}, {})", v.x, v.y, v.z, v.w);
					})
			.def_static("zero", &gpukit::Vec4f::zero)
			.def_static("one", &gpukit::Vec4f::one);

	py::class_<gpukit::Mat4>(m, "Mat4")
			.def(py::init<float>(), py::arg("value") = 1.0f)
			.def(py::self + py::self)
			.def(py::self - py::self)
			.def(py::self * py::self)
			.def(py::self == py::self)
			.def("transpose", &gpukit::Mat4::transpose)
			.def("inverse", &gpukit::Mat4::inverse)
			.def_static("empty", &gpukit::Mat4::empty)
			.def_static("translate", &gpukit::Mat4::translate)
			.def_static("scale", &gpukit::Mat4::scale)
			.def_static("from_euler_angles", &gpukit::Mat4::from_euler_angles)
			.def_static("look_at", &gpukit::Mat4::look_at)
			.def_static("perspective", &gpukit::Mat4::perspective)
			.def_static("ortho", &gpukit::Mat4::ortho);

	py::class_<gpukit::Color>(m, "Color")
			.def(py::init<float>(), py::arg("value") = 0.0f)
			.def(py::init<float, float, float, float>(), py::arg("r"), py::arg("g"), py::arg("b"),
					py::arg("a") = 1.0f)
			.def(py::init<uint32_t>())
			.def_readwrite("r", &gpukit::Color::r)
			.def_readwrite("g", &gpukit::Color::g)
			.def_readwrite("b", &gpukit::Color::b)
			.def_readwrite("a", &gpukit::Color::a)
			.def("as_uint", &gpukit::Color::as_uint)
			.def(py::self == py::self)
			.def("__repr__", [](const gpukit::Color& c) {
				return std::format("Color({}, {}, {}, {})", c.r, c.g, c.b, c.a);
			});

	m.attr("COLOR_BLACK") = gpukit::COLOR_BLACK;
	m.attr("COLOR_WHITE") = gpukit::COLOR_WHITE;
	m.attr("COLOR_RED") = gpukit::COLOR_RED;
	m.attr("COLOR_GREEN") = gpukit::COLOR_GREEN;
	m.attr("COLOR_BLUE") = gpukit::COLOR_BLUE;
	m.attr("COLOR_YELLOW") = gpukit::COLOR_YELLOW;
	m.attr("COLOR_CYAN") = gpukit::COLOR_CYAN;
	m.attr("COLOR_MAGENTA") = gpukit::COLOR_MAGENTA;
	m.attr("COLOR_GRAY") = gpukit::COLOR_GRAY;
	m.attr("COLOR_ORANGE") = gpukit::COLOR_ORANGE;
	m.attr("COLOR_TRANSPARENT") = gpukit::COLOR_TRANSPARENT;
}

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

	bool get_is_static() { return _get()->is_static; }
	void set_is_static(bool p_is_static) { _get()->is_static = p_is_static; }

	bool get_use_gravity() { return _get()->use_gravity; }
	void set_use_gravity(bool p_use_gravity) { _get()->use_gravity = p_use_gravity; }

	float get_inverse_mass() { return _get()->get_inverse_mass(); }
	void add_force(const gpukit::Vec3f& p_force) { _get()->add_force(p_force); }
	void add_impulse(const gpukit::Vec3f& p_impulse) { _get()->add_impulse(p_impulse); }
	void add_torque(const gpukit::Vec3f& p_torque) { _get()->add_torque(p_torque); }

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

static void _bind_components(py::module_& m) {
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
			.export_values()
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

	py::class_<PyRigidbodyProxy>(m, "Rigidbody")
			.def(py::init<Registry&, Entity, bool>(), py::arg("registry"), py::arg("entity"),
					py::arg("should_assign") = false)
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
			.def_property(
					"is_static", &PyRigidbodyProxy::get_is_static, &PyRigidbodyProxy::set_is_static)
			.def_property("use_gravity", &PyRigidbodyProxy::get_use_gravity,
					&PyRigidbodyProxy::set_use_gravity)
			.def("get_inverse_mass", &PyRigidbodyProxy::get_inverse_mass)
			.def("add_force", &PyRigidbodyProxy::add_force)
			.def("add_impulse", &PyRigidbodyProxy::add_impulse)
			.def("add_torque", &PyRigidbodyProxy::add_torque);

	py::native_enum<ColliderType>(m, "ColliderType", "enum.IntEnum")
			.value("SPHERE", ColliderType::SPHERE)
			.value("BOX", ColliderType::BOX)
			.value("PLANE", ColliderType::PLANE)
			.finalize();

	py::class_<PyColliderProxy>(m, "Collider")
			.def(py::init<Registry&, Entity, bool>(), py::arg("registry"), py::arg("entity"),
					py::arg("should_assign") = false)
			.def_property("type", &PyColliderProxy::get_type, &PyColliderProxy::set_type)
			.def_property("offset", &PyColliderProxy::get_offset, &PyColliderProxy::set_offset,
					py::return_value_policy::reference_internal)
			.def_property("radius", &PyColliderProxy::get_radius, &PyColliderProxy::set_radius)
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
}

static py::object _py_add_component(Registry& self, Entity entity, const py::handle& comp_type) {
	if (comp_type.is(py::type::of<PyTransformProxy>())) {
		return py::cast(PyTransformProxy(self, entity, true));
	}
	if (comp_type.is(py::type::of<PyMeshProxy>())) {
		if (!self.has<Transform>(entity)) {
			self.assign<Transform>(entity);
		}
		return py::cast(PyMeshProxy(self, entity, true));
	}
	if (comp_type.is(py::type::of<PyMaterialProxy>())) {
		return py::cast(PyMaterialProxy(self, entity, true));
	}
	if (comp_type.is(py::type::of<PyCameraProxy>())) {
		if (!self.has<Transform>(entity)) {
			self.assign<Transform>(entity);
		}
		return py::cast(PyCameraProxy(self, entity, true));
	}
	if (comp_type.is(py::type::of<PyLightProxy>())) {
		if (!self.has<Transform>(entity)) {
			self.assign<Transform>(entity);
		}
		return py::cast(PyLightProxy(self, entity, true));
	}
	if (comp_type.is(py::type::of<PyRigidbodyProxy>())) {
		if (!self.has<Transform>(entity)) {
			self.assign<Transform>(entity);
		}
		return py::cast(PyRigidbodyProxy(self, entity, true));
	}
	if (comp_type.is(py::type::of<PyColliderProxy>())) {
		if (!self.has<Transform>(entity)) {
			self.assign<Transform>(entity);
		}
		return py::cast(PyColliderProxy(self, entity, true));
	}
	throw py::type_error(
			std::format("Unsupported component type: {}", py::str(comp_type).cast<std::string>()));
}

static py::object _py_get_component(Registry& self, Entity entity, const py::handle& comp_type) {
	if (comp_type.is(py::type::of<PyTransformProxy>())) {
		return py::cast(PyTransformProxy(self, entity, false));
	}
	if (comp_type.is(py::type::of<PyMeshProxy>())) {
		return py::cast(PyMeshProxy(self, entity, false));
	}
	if (comp_type.is(py::type::of<PyMaterialProxy>())) {
		return py::cast(PyMaterialProxy(self, entity, false));
	}
	if (comp_type.is(py::type::of<PyCameraProxy>())) {
		return py::cast(PyCameraProxy(self, entity, false));
	}
	if (comp_type.is(py::type::of<PyLightProxy>())) {
		return py::cast(PyLightProxy(self, entity, false));
	}
	if (comp_type.is(py::type::of<PyRigidbodyProxy>())) {
		return py::cast(PyRigidbodyProxy(self, entity, false));
	}
	if (comp_type.is(py::type::of<PyColliderProxy>())) {
		return py::cast(PyColliderProxy(self, entity, false));
	}
	throw py::type_error(
			std::format("Unsupported component type: {}", py::str(comp_type).cast<std::string>()));
}

static bool _py_has_component(const Registry& self, Entity entity, const py::handle& comp_type) {
	if (comp_type.is(py::type::of<PyTransformProxy>())) {
		return self.has<Transform>(entity);
	}
	if (comp_type.is(py::type::of<PyMeshProxy>())) {
		return self.has<MeshComponent>(entity);
	}
	if (comp_type.is(py::type::of<PyMaterialProxy>())) {
		return self.has<MaterialComponent>(entity);
	}
	if (comp_type.is(py::type::of<PyCameraProxy>())) {
		return self.has<CameraComponent>(entity);
	}
	if (comp_type.is(py::type::of<PyLightProxy>())) {
		return self.has<LightComponent>(entity);
	}
	if (comp_type.is(py::type::of<PyRigidbodyProxy>())) {
		return self.has<Rigidbody>(entity);
	}
	if (comp_type.is(py::type::of<PyColliderProxy>())) {
		return self.has<Collider>(entity);
	}
	throw py::type_error(
			std::format("Unsupported component type: {}", py::str(comp_type).cast<std::string>()));
}

static bool _py_remove_component(Registry& self, Entity entity, const py::handle& comp_type) {
	if (comp_type.is(py::type::of<PyTransformProxy>())) {
		return self.remove<Transform>(entity);
	}
	if (comp_type.is(py::type::of<PyMeshProxy>())) {
		return self.remove<MeshComponent>(entity);
	}
	if (comp_type.is(py::type::of<PyMaterialProxy>())) {
		return self.remove<MaterialComponent>(entity);
	}
	if (comp_type.is(py::type::of<PyCameraProxy>())) {
		return self.remove<CameraComponent>(entity);
	}
	if (comp_type.is(py::type::of<PyLightProxy>())) {
		return self.remove<LightComponent>(entity);
	}
	if (comp_type.is(py::type::of<PyRigidbodyProxy>())) {
		return self.remove<Rigidbody>(entity);
	}
	if (comp_type.is(py::type::of<PyColliderProxy>())) {
		return self.remove<Collider>(entity);
	}
	throw py::type_error(
			std::format("Unsupported component type: {}", py::str(comp_type).cast<std::string>()));
}

static void _bind_ecs(py::module_& m) {
	py::class_<Entity>(m, "Entity")
			.def(py::init<>())
			.def("__int__", [](const Entity& e) { return (uint64_t)e; })
			.def_static("create_id", &create_entity_id)
			.def_static("get_index", &get_entity_index)
			.def_static("get_version", &get_entity_version)
			.def_static("is_valid", &is_entity_valid);

	py::class_<Registry>(m, "Registry")
			.def(py::init<>())
			.def("clear", &Registry::clear)
			.def("spawn", &Registry::spawn)
			.def("is_valid", &Registry::is_valid)
			.def("despawn", &Registry::despawn)
			.def("entities",
					[](Registry& self) {
						std::vector<Entity> result;
						for (Entity e : self.view<>()) {
							result.push_back(e);
						}
						return result;
					})
			.def("add_component", &_py_add_component, py::arg("entity"), py::arg("component_type"))
			.def("get_component", &_py_get_component, py::arg("entity"), py::arg("component_type"))
			.def("has_component", &_py_has_component, py::arg("entity"), py::arg("component_type"))
			.def("remove_component", &_py_remove_component, py::arg("entity"),
					py::arg("component_type"));

	py::class_<System, PySystem, py::smart_holder>(m, "System")
			.def(py::init<>())
			.def("on_init", &System::on_init)
			.def("on_update", &System::on_update)
			.def("on_destroy", &System::on_destroy);

	py::class_<World, Registry>(m, "World")
			.def(py::init<>())
			.def("update", &World::update, py::arg("dt") = 0.016f)
			.def("cleanup", &World::cleanup)
			.def("add_system", &World::add_system);
}

static void _bind_systems(py::module_& m) {
	py::class_<Timer>(m, "Timer")
			.def(py::init<>())
			.def("reset", &Timer::reset)
			.def("tick", &Timer::tick)
			.def("get_delta_time", &Timer::get_delta_time)
			.def("get_delta_milliseconds", &Timer::get_delta_milliseconds)
			.def("get_total_time", &Timer::get_total_time);

	py::class_<GpuContext>(m, "GpuContext").def(py::init<>()).def("select", &GpuContext::select);

	py::class_<Window, py::smart_holder>(m, "Window")
			.def(py::init<GpuContext&, const gpukit::Vec2u&, const char*>())
			.def("should_close", &Window::should_close)
			.def("get_size", &Window::get_size)
			.def("poll_events", &Window::poll_events);

	py::class_<RenderingSystem, System, py::smart_holder>(m, "RenderingSystem")
			.def(py::init<GpuContext&, std::shared_ptr<Window>>());

	py::class_<PhysicsSystem, System, py::smart_holder>(m, "PhysicsSystem")
			.def(py::init<>())
			.def(py::init<GpuContext&>())
			.def("set_gravity", &PhysicsSystem::set_gravity)
			.def("get_gravity", &PhysicsSystem::get_gravity,
					py::return_value_policy::reference_internal)
			.def("set_fixed_timestep", &PhysicsSystem::set_fixed_timestep)
			.def("get_fixed_timestep", &PhysicsSystem::get_fixed_timestep);
}

static void _bind_input(py::module_& m) {
	// Event structures
	py::class_<WindowResizeEvent>(m, "WindowResizeEvent")
			.def_readwrite("size", &WindowResizeEvent::size);
	py::class_<WindowMinimizeEvent>(m, "WindowMinimizeEvent").def(py::init<>());
	py::class_<WindowCloseEvent>(m, "WindowCloseEvent").def(py::init<>());
	py::class_<KeyPressEvent>(m, "KeyPressEvent")
			.def_readwrite("key_code", &KeyPressEvent::key_code);
	py::class_<KeyReleaseEvent>(m, "KeyReleaseEvent")
			.def_readwrite("key_code", &KeyReleaseEvent::key_code);
	py::class_<KeyTypeEvent>(m, "KeyTypeEvent").def_readwrite("text", &KeyTypeEvent::text);
	py::class_<MouseMoveEvent>(m, "MouseMoveEvent")
			.def_readwrite("position", &MouseMoveEvent::position);
	py::class_<MouseScrollEvent>(m, "MouseScrollEvent")
			.def_readwrite("offset", &MouseScrollEvent::offset);
	py::class_<MousePressEvent>(m, "MousePressEvent")
			.def_readwrite("button_code", &MousePressEvent::button_code);
	py::class_<MouseReleaseEvent>(m, "MouseReleaseEvent")
			.def_readwrite("button_code", &MouseReleaseEvent::button_code);

	// Event Subscriptions
	py::native_enum<PyEventType>(m, "EventType", "enum.Enum")
			.value("WINDOW_RESIZE", PyEventType::WINDOW_RESIZE)
			.value("WINDOW_MINIMIZE", PyEventType::WINDOW_MINIMIZE)
			.value("WINDOW_CLOSE", PyEventType::WINDOW_CLOSE)
			.value("KEY_PRESS", PyEventType::KEY_PRESS)
			.value("KEY_RELEASE", PyEventType::KEY_RELEASE)
			.value("KEY_TYPE", PyEventType::KEY_TYPE)
			.value("MOUSE_MOVE", PyEventType::MOUSE_MOVE)
			.value("MOUSE_SCROLL", PyEventType::MOUSE_SCROLL)
			.value("MOUSE_PRESS", PyEventType::MOUSE_PRESS)
			.value("MOUSE_RELEASE", PyEventType::MOUSE_RELEASE)
			.export_values()
			.finalize();

	m.def("subscribe_event", &_py_subscribe_event);
	m.def("unsubscribe_event", &_py_unsubscribe_event);
	m.def("unsubscribe_event", &_py_unsubscribe_event_by_id);

	// Input Static Class
	py::class_<Input>(m, "Input")
			.def_static("init", &Input::init)
			.def_static("is_key_pressed_once", &Input::is_key_pressed_once)
			.def_static("is_key_pressed", &Input::is_key_pressed)
			.def_static("is_key_released", &Input::is_key_released)
			.def_static("is_mouse_pressed", &Input::is_mouse_pressed)
			.def_static("is_mouse_released", &Input::is_mouse_released)
			.def_static("get_mouse_position", &Input::get_mouse_position)
			.def_static("get_scroll_offset", &Input::get_scroll_offset);

	// Enums
	py::native_enum<MouseButton>(m, "MouseButton", "enum.IntEnum")
			.value("LEFT", MouseButton::LEFT)
			.value("MIDDLE", MouseButton::MIDDLE)
			.value("RIGHT", MouseButton::RIGHT)
			.value("X1", MouseButton::X1)
			.value("X2", MouseButton::X2)
			.export_values()
			.finalize();

	// Massive KeyCode Enum
	py::native_enum<KeyCode>(m, "KeyCode", "enum.IntEnum")
			.value("UNKNOWN", KeyCode::UNKNOWN)
			.value("RETURN", KeyCode::RETURN)
			.value("ESCAPE", KeyCode::ESCAPE)
			.value("BACKSPACE", KeyCode::BACKSPACE)
			.value("TAB", KeyCode::TAB)
			.value("SPACE", KeyCode::SPACE)
			.value("EXCLAIM", KeyCode::EXCLAIM)
			.value("QUOTEDBL", KeyCode::QUOTEDBL)
			.value("HASH", KeyCode::HASH)
			.value("PERCENT", KeyCode::PERCENT)
			.value("DOLLAR", KeyCode::DOLLAR)
			.value("AMPERSAND", KeyCode::AMPERSAND)
			.value("QUOTE", KeyCode::QUOTE)
			.value("LEFTPAREN", KeyCode::LEFTPAREN)
			.value("RIGHTPAREN", KeyCode::RIGHTPAREN)
			.value("ASTERISK", KeyCode::ASTERISK)
			.value("PLUS", KeyCode::PLUS)
			.value("COMMA", KeyCode::COMMA)
			.value("MINUS", KeyCode::MINUS)
			.value("PERIOD", KeyCode::PERIOD)
			.value("SLASH", KeyCode::SLASH)
			.value("N0", KeyCode::N0)
			.value("N1", KeyCode::N1)
			.value("N2", KeyCode::N2)
			.value("N3", KeyCode::N3)
			.value("N4", KeyCode::N4)
			.value("N5", KeyCode::N5)
			.value("N6", KeyCode::N6)
			.value("N7", KeyCode::N7)
			.value("N8", KeyCode::N8)
			.value("N9", KeyCode::N9)
			.value("COLON", KeyCode::COLON)
			.value("SEMICOLON", KeyCode::SEMICOLON)
			.value("LESS", KeyCode::LESS)
			.value("EQUALS", KeyCode::EQUALS)
			.value("GREATER", KeyCode::GREATER)
			.value("QUESTION", KeyCode::QUESTION)
			.value("AT", KeyCode::AT)
			.value("LEFTBRACKET", KeyCode::LEFTBRACKET)
			.value("BACKSLASH", KeyCode::BACKSLASH)
			.value("RIGHTBRACKET", KeyCode::RIGHTBRACKET)
			.value("CARET", KeyCode::CARET)
			.value("UNDERSCORE", KeyCode::UNDERSCORE)
			.value("BACKQUOTE", KeyCode::BACKQUOTE)
			.value("A", KeyCode::A)
			.value("B", KeyCode::B)
			.value("C", KeyCode::C)
			.value("D", KeyCode::D)
			.value("E", KeyCode::E)
			.value("F", KeyCode::F)
			.value("G", KeyCode::G)
			.value("H", KeyCode::H)
			.value("I", KeyCode::I)
			.value("J", KeyCode::J)
			.value("K", KeyCode::K)
			.value("L", KeyCode::L)
			.value("M", KeyCode::M)
			.value("N", KeyCode::N)
			.value("O", KeyCode::O)
			.value("P", KeyCode::P)
			.value("Q", KeyCode::Q)
			.value("R", KeyCode::R)
			.value("S", KeyCode::S)
			.value("T", KeyCode::T)
			.value("U", KeyCode::U)
			.value("V", KeyCode::V)
			.value("W", KeyCode::W)
			.value("X", KeyCode::X)
			.value("Y", KeyCode::Y)
			.value("Z", KeyCode::Z)
			.value("DELETE", KeyCode::DELETE)
			.value("CAPSLOCK", KeyCode::CAPSLOCK)
			.value("F1", KeyCode::F1)
			.value("F2", KeyCode::F2)
			.value("F3", KeyCode::F3)
			.value("F4", KeyCode::F4)
			.value("F5", KeyCode::F5)
			.value("F6", KeyCode::F6)
			.value("F7", KeyCode::F7)
			.value("F8", KeyCode::F8)
			.value("F9", KeyCode::F9)
			.value("F10", KeyCode::F10)
			.value("F11", KeyCode::F11)
			.value("F12", KeyCode::F12)
			.value("PRINTSCREEN", KeyCode::PRINTSCREEN)
			.value("SCROLLLOCK", KeyCode::SCROLLLOCK)
			.value("PAUSE", KeyCode::PAUSE)
			.value("INSERT", KeyCode::INSERT)
			.value("HOME", KeyCode::HOME)
			.value("PAGEUP", KeyCode::PAGEUP)
			.value("END", KeyCode::END)
			.value("PAGEDOWN", KeyCode::PAGEDOWN)
			.value("ARROW_RIGHT", KeyCode::RIGHT)
			.value("ARROW_LEFT", KeyCode::LEFT)
			.value("ARROW_DOWN", KeyCode::DOWN)
			.value("ARROW_UP", KeyCode::UP)
			.value("NUMLOCKCLEAR", KeyCode::NUMLOCKCLEAR)
			.value("KP_DIVIDE", KeyCode::KP_DIVIDE)
			.value("KP_MULTIPLY", KeyCode::KP_MULTIPLY)
			.value("KP_MINUS", KeyCode::KP_MINUS)
			.value("KP_PLUS", KeyCode::KP_PLUS)
			.value("KP_ENTER", KeyCode::KP_ENTER)
			.value("KP_1", KeyCode::KP_1)
			.value("KP_2", KeyCode::KP_2)
			.value("KP_3", KeyCode::KP_3)
			.value("KP_4", KeyCode::KP_4)
			.value("KP_5", KeyCode::KP_5)
			.value("KP_6", KeyCode::KP_6)
			.value("KP_7", KeyCode::KP_7)
			.value("KP_8", KeyCode::KP_8)
			.value("KP_9", KeyCode::KP_9)
			.value("KP_0", KeyCode::KP_0)
			.value("KP_PERIOD", KeyCode::KP_PERIOD)
			.value("APPLICATION", KeyCode::APPLICATION)
			.value("POWER", KeyCode::POWER)
			.value("KP_EQUALS", KeyCode::KP_EQUALS)
			.value("F13", KeyCode::F13)
			.value("F14", KeyCode::F14)
			.value("F15", KeyCode::F15)
			.value("F16", KeyCode::F16)
			.value("F17", KeyCode::F17)
			.value("F18", KeyCode::F18)
			.value("F19", KeyCode::F19)
			.value("F20", KeyCode::F20)
			.value("F21", KeyCode::F21)
			.value("F22", KeyCode::F22)
			.value("F23", KeyCode::F23)
			.value("F24", KeyCode::F24)
			.value("EXECUTE", KeyCode::EXECUTE)
			.value("HELP", KeyCode::HELP)
			.value("MENU", KeyCode::MENU)
			.value("SELECT", KeyCode::SELECT)
			.value("STOP", KeyCode::STOP)
			.value("AGAIN", KeyCode::AGAIN)
			.value("UNDO", KeyCode::UNDO)
			.value("CUT", KeyCode::CUT)
			.value("COPY", KeyCode::COPY)
			.value("PASTE", KeyCode::PASTE)
			.value("FIND", KeyCode::FIND)
			.value("MUTE", KeyCode::MUTE)
			.value("VOLUMEUP", KeyCode::VOLUMEUP)
			.value("VOLUMEDOWN", KeyCode::VOLUMEDOWN)
			.value("KP_COMMA", KeyCode::KP_COMMA)
			.value("KP_EQUALSAS400", KeyCode::KP_EQUALSAS400)
			.value("ALTERASE", KeyCode::ALTERASE)
			.value("SYSREQ", KeyCode::SYSREQ)
			.value("CANCEL", KeyCode::CANCEL)
			.value("CLEAR", KeyCode::CLEAR)
			.value("PRIOR", KeyCode::PRIOR)
			.value("RETURN2", KeyCode::RETURN2)
			.value("SEPARATOR", KeyCode::SEPARATOR)
			.value("OUT", KeyCode::OUT)
			.value("OPER", KeyCode::OPER)
			.value("CLEARAGAIN", KeyCode::CLEARAGAIN)
			.value("CRSEL", KeyCode::CRSEL)
			.value("EXSEL", KeyCode::EXSEL)
			.value("KP_00", KeyCode::KP_00)
			.value("KP_000", KeyCode::KP_000)
			.value("THOUSANDSSEPARATOR", KeyCode::THOUSANDSSEPARATOR)
			.value("DECIMALSEPARATOR", KeyCode::DECIMALSEPARATOR)
			.value("CURRENCYUNIT", KeyCode::CURRENCYUNIT)
			.value("CURRENCYSUBUNIT", KeyCode::CURRENCYSUBUNIT)
			.value("KP_LEFTPAREN", KeyCode::KP_LEFTPAREN)
			.value("KP_RIGHTPAREN", KeyCode::KP_RIGHTPAREN)
			.value("KP_LEFTBRACE", KeyCode::KP_LEFTBRACE)
			.value("KP_RIGHTBRACE", KeyCode::KP_RIGHTBRACE)
			.value("KP_TAB", KeyCode::KP_TAB)
			.value("KP_BACKSPACE", KeyCode::KP_BACKSPACE)
			.value("KP_A", KeyCode::KP_A)
			.value("KP_B", KeyCode::KP_B)
			.value("KP_C", KeyCode::KP_C)
			.value("KP_D", KeyCode::KP_D)
			.value("KP_E", KeyCode::KP_E)
			.value("KP_F", KeyCode::KP_F)
			.value("KP_XOR", KeyCode::KP_XOR)
			.value("KP_POWER", KeyCode::KP_POWER)
			.value("KP_PERCENT", KeyCode::KP_PERCENT)
			.value("KP_LESS", KeyCode::KP_LESS)
			.value("KP_GREATER", KeyCode::KP_GREATER)
			.value("KP_AMPERSAND", KeyCode::KP_AMPERSAND)
			.value("KP_DBLAMPERSAND", KeyCode::KP_DBLAMPERSAND)
			.value("KP_VERTICALBAR", KeyCode::KP_VERTICALBAR)
			.value("KP_DBLVERTICALBAR", KeyCode::KP_DBLVERTICALBAR)
			.value("KP_COLON", KeyCode::KP_COLON)
			.value("KP_HASH", KeyCode::KP_HASH)
			.value("KP_SPACE", KeyCode::KP_SPACE)
			.value("KP_AT", KeyCode::KP_AT)
			.value("KP_EXCLAM", KeyCode::KP_EXCLAM)
			.value("KP_MEMSTORE", KeyCode::KP_MEMSTORE)
			.value("KP_MEMRECALL", KeyCode::KP_MEMRECALL)
			.value("KP_MEMCLEAR", KeyCode::KP_MEMCLEAR)
			.value("KP_MEMADD", KeyCode::KP_MEMADD)
			.value("KP_MEMSUBTRACT", KeyCode::KP_MEMSUBTRACT)
			.value("KP_MEMMULTIPLY", KeyCode::KP_MEMMULTIPLY)
			.value("KP_MEMDIVIDE", KeyCode::KP_MEMDIVIDE)
			.value("KP_PLUSMINUS", KeyCode::KP_PLUSMINUS)
			.value("KP_CLEAR", KeyCode::KP_CLEAR)
			.value("KP_CLEARENTRY", KeyCode::KP_CLEARENTRY)
			.value("KP_BINARY", KeyCode::KP_BINARY)
			.value("KP_OCTAL", KeyCode::KP_OCTAL)
			.value("KP_DECIMAL", KeyCode::KP_DECIMAL)
			.value("KP_HEXADECIMAL", KeyCode::KP_HEXADECIMAL)
			.value("LEFT_CTRL", KeyCode::LEFT_CTRL)
			.value("LEFT_SHIFT", KeyCode::LEFT_SHIFT)
			.value("LEFT_ALT", KeyCode::LEFT_ALT)
			.value("LEFT_GUI", KeyCode::LEFT_GUI)
			.value("RIGHT_CTRL", KeyCode::RIGHT_CTRL)
			.value("RIGHT_SHIFT", KeyCode::RIGHT_SHIFT)
			.value("RIGHT_ALT", KeyCode::RIGHT_ALT)
			.value("RIGHT_GUI", KeyCode::RIGHT_GUI)
			.value("MODE", KeyCode::MODE)
			.value("AUDIONEXT", KeyCode::AUDIONEXT)
			.value("AUDIOPREV", KeyCode::AUDIOPREV)
			.value("AUDIOSTOP", KeyCode::AUDIOSTOP)
			.value("AUDIOPLAY", KeyCode::AUDIOPLAY)
			.value("AUDIOMUTE", KeyCode::AUDIOMUTE)
			.value("MEDIASELECT", KeyCode::MEDIASELECT)
			.value("WWW", KeyCode::WWW)
			.value("MAIL", KeyCode::MAIL)
			.value("CALCULATOR", KeyCode::CALCULATOR)
			.value("COMPUTER", KeyCode::COMPUTER)
			.value("AC_SEARCH", KeyCode::AC_SEARCH)
			.value("AC_HOME", KeyCode::AC_HOME)
			.value("AC_BACK", KeyCode::AC_BACK)
			.value("AC_FORWARD", KeyCode::AC_FORWARD)
			.value("AC_STOP", KeyCode::AC_STOP)
			.value("AC_REFRESH", KeyCode::AC_REFRESH)
			.value("AC_BOOKMARKS", KeyCode::AC_BOOKMARKS)
			.value("BRIGHTNESSDOWN", KeyCode::BRIGHTNESSDOWN)
			.value("BRIGHTNESSUP", KeyCode::BRIGHTNESSUP)
			.value("DISPLAYSWITCH", KeyCode::DISPLAYSWITCH)
			.value("KBDILLUMTOGGLE", KeyCode::KBDILLUMTOGGLE)
			.value("KBDILLUMDOWN", KeyCode::KBDILLUMDOWN)
			.value("KBDILLUMUP", KeyCode::KBDILLUMUP)
			.value("EJECT", KeyCode::EJECT)
			.value("SLEEP", KeyCode::SLEEP)
			.value("APP1", KeyCode::APP1)
			.value("APP2", KeyCode::APP2)
			.value("AUDIOREWIND", KeyCode::AUDIOREWIND)
			.value("AUDIOFASTFORWARD", KeyCode::AUDIOFASTFORWARD)
			.value("SOFTLEFT", KeyCode::SOFTLEFT)
			.value("SOFTRIGHT", KeyCode::SOFTRIGHT)
			.value("CALL", KeyCode::CALL)
			.value("ENDCALL", KeyCode::ENDCALL)
			.export_values()
			.finalize();
}

PYBIND11_MODULE(_glsim, m, py::mod_gil_not_used()) {
	_bind_math(m);
	_bind_components(m);
	_bind_ecs(m);
	_bind_systems(m);
	_bind_input(m);

	// Release Python event callbacks while the interpreter is still alive
	m.add_object("_cleanup", py::capsule([]() {
		for (const auto& [type, id] : s_py_event_subscriptions) {
			_py_unsubscribe_event_by_id(type, id);
		}
		s_py_event_subscriptions.clear();
	}));
}

} // namespace glsim
