#include "array_bridge.h"
#include "bindings.h"
#include "component_proxies.h"
#include "core/registry.h"
#include "core/system.h"
#include "core/world.h"

#include <pybind11/stl.h>
#include <pybind11/trampoline_self_life_support.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <format>
#include <string>
#include <utility>
#include <vector>

namespace glsim {

namespace {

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

py::object py_add_component(Registry& p_self, Entity p_entity, const py::handle& p_comp_type) {
	if (p_comp_type.is(py::type::of<PyTransformProxy>())) {
		return py::cast(PyTransformProxy(p_self, p_entity, true));
	}
	if (p_comp_type.is(py::type::of<PyMeshProxy>())) {
		if (!p_self.has<Transform>(p_entity)) {
			p_self.assign<Transform>(p_entity);
		}
		return py::cast(PyMeshProxy(p_self, p_entity, true));
	}
	if (p_comp_type.is(py::type::of<PyMaterialProxy>())) {
		return py::cast(PyMaterialProxy(p_self, p_entity, true));
	}
	if (p_comp_type.is(py::type::of<PyCameraProxy>())) {
		if (!p_self.has<Transform>(p_entity)) {
			p_self.assign<Transform>(p_entity);
		}
		return py::cast(PyCameraProxy(p_self, p_entity, true));
	}
	if (p_comp_type.is(py::type::of<PyLightProxy>())) {
		if (!p_self.has<Transform>(p_entity)) {
			p_self.assign<Transform>(p_entity);
		}
		return py::cast(PyLightProxy(p_self, p_entity, true));
	}
	if (p_comp_type.is(py::type::of<PyRigidbodyProxy>())) {
		if (!p_self.has<Transform>(p_entity)) {
			p_self.assign<Transform>(p_entity);
		}
		return py::cast(PyRigidbodyProxy(p_self, p_entity, true));
	}
	if (p_comp_type.is(py::type::of<PyColliderProxy>())) {
		if (!p_self.has<Transform>(p_entity)) {
			p_self.assign<Transform>(p_entity);
		}
		return py::cast(PyColliderProxy(p_self, p_entity, true));
	}
	if (p_comp_type.is(py::type::of<PyInstancedMeshProxy>())) {
		return py::cast(PyInstancedMeshProxy(p_self, p_entity, true));
	}
	if (p_comp_type.is(py::type::of<PyFieldPlaneProxy>())) {
		if (!p_self.has<Transform>(p_entity)) {
			p_self.assign<Transform>(p_entity);
		}
		return py::cast(PyFieldPlaneProxy(p_self, p_entity, true));
	}
	if (p_comp_type.is(py::type::of<PyLineBatchProxy>())) {
		if (!p_self.has<Transform>(p_entity)) {
			p_self.assign<Transform>(p_entity);
		}
		return py::cast(PyLineBatchProxy(p_self, p_entity, true));
	}
	throw py::type_error(std::format(
			"Unsupported component type: {}", py::str(p_comp_type).cast<std::string>()));
}

py::object py_get_component(Registry& p_self, Entity p_entity, const py::handle& p_comp_type) {
	if (p_comp_type.is(py::type::of<PyTransformProxy>())) {
		return py::cast(PyTransformProxy(p_self, p_entity, false));
	}
	if (p_comp_type.is(py::type::of<PyMeshProxy>())) {
		return py::cast(PyMeshProxy(p_self, p_entity, false));
	}
	if (p_comp_type.is(py::type::of<PyMaterialProxy>())) {
		return py::cast(PyMaterialProxy(p_self, p_entity, false));
	}
	if (p_comp_type.is(py::type::of<PyCameraProxy>())) {
		return py::cast(PyCameraProxy(p_self, p_entity, false));
	}
	if (p_comp_type.is(py::type::of<PyLightProxy>())) {
		return py::cast(PyLightProxy(p_self, p_entity, false));
	}
	if (p_comp_type.is(py::type::of<PyRigidbodyProxy>())) {
		return py::cast(PyRigidbodyProxy(p_self, p_entity, false));
	}
	if (p_comp_type.is(py::type::of<PyColliderProxy>())) {
		return py::cast(PyColliderProxy(p_self, p_entity, false));
	}
	if (p_comp_type.is(py::type::of<PyInstancedMeshProxy>())) {
		return py::cast(PyInstancedMeshProxy(p_self, p_entity, false));
	}
	if (p_comp_type.is(py::type::of<PyFieldPlaneProxy>())) {
		return py::cast(PyFieldPlaneProxy(p_self, p_entity, false));
	}
	if (p_comp_type.is(py::type::of<PyLineBatchProxy>())) {
		return py::cast(PyLineBatchProxy(p_self, p_entity, false));
	}
	throw py::type_error(std::format(
			"Unsupported component type: {}", py::str(p_comp_type).cast<std::string>()));
}

bool py_has_component(const Registry& p_self, Entity p_entity, const py::handle& p_comp_type) {
	if (p_comp_type.is(py::type::of<PyTransformProxy>())) {
		return p_self.has<Transform>(p_entity);
	}
	if (p_comp_type.is(py::type::of<PyMeshProxy>())) {
		return p_self.has<MeshComponent>(p_entity);
	}
	if (p_comp_type.is(py::type::of<PyMaterialProxy>())) {
		return p_self.has<MaterialComponent>(p_entity);
	}
	if (p_comp_type.is(py::type::of<PyCameraProxy>())) {
		return p_self.has<CameraComponent>(p_entity);
	}
	if (p_comp_type.is(py::type::of<PyLightProxy>())) {
		return p_self.has<LightComponent>(p_entity);
	}
	if (p_comp_type.is(py::type::of<PyRigidbodyProxy>())) {
		return p_self.has<Rigidbody>(p_entity);
	}
	if (p_comp_type.is(py::type::of<PyColliderProxy>())) {
		return p_self.has<Collider>(p_entity);
	}
	if (p_comp_type.is(py::type::of<PyInstancedMeshProxy>())) {
		return p_self.has<InstancedMeshComponent>(p_entity);
	}
	if (p_comp_type.is(py::type::of<PyFieldPlaneProxy>())) {
		return p_self.has<FieldPlaneComponent>(p_entity);
	}
	if (p_comp_type.is(py::type::of<PyLineBatchProxy>())) {
		return p_self.has<LineBatchComponent>(p_entity);
	}
	throw py::type_error(std::format(
			"Unsupported component type: {}", py::str(p_comp_type).cast<std::string>()));
}

bool py_remove_component(Registry& p_self, Entity p_entity, const py::handle& p_comp_type) {
	if (p_comp_type.is(py::type::of<PyTransformProxy>())) {
		return p_self.remove<Transform>(p_entity);
	}
	if (p_comp_type.is(py::type::of<PyMeshProxy>())) {
		return p_self.remove<MeshComponent>(p_entity);
	}
	if (p_comp_type.is(py::type::of<PyMaterialProxy>())) {
		return p_self.remove<MaterialComponent>(p_entity);
	}
	if (p_comp_type.is(py::type::of<PyCameraProxy>())) {
		return p_self.remove<CameraComponent>(p_entity);
	}
	if (p_comp_type.is(py::type::of<PyLightProxy>())) {
		return p_self.remove<LightComponent>(p_entity);
	}
	if (p_comp_type.is(py::type::of<PyRigidbodyProxy>())) {
		return p_self.remove<Rigidbody>(p_entity);
	}
	if (p_comp_type.is(py::type::of<PyColliderProxy>())) {
		return p_self.remove<Collider>(p_entity);
	}
	if (p_comp_type.is(py::type::of<PyInstancedMeshProxy>())) {
		return p_self.remove<InstancedMeshComponent>(p_entity);
	}
	if (p_comp_type.is(py::type::of<PyFieldPlaneProxy>())) {
		return p_self.remove<FieldPlaneComponent>(p_entity);
	}
	if (p_comp_type.is(py::type::of<PyLineBatchProxy>())) {
		return p_self.remove<LineBatchComponent>(p_entity);
	}
	throw py::type_error(std::format(
			"Unsupported component type: {}", py::str(p_comp_type).cast<std::string>()));
}

std::vector<Entity> collect_entities(
		Registry& p_self, const py::handle& p_comp_type, py::object p_entities_opt) {
	if (p_entities_opt && !p_entities_opt.is_none()) {
		return p_entities_opt.cast<std::vector<Entity>>();
	}
	std::vector<Entity> out;
	if (p_comp_type.is(py::type::of<PyTransformProxy>())) {
		for (Entity e : p_self.view<Transform>()) {
			out.push_back(e);
		}
	} else if (p_comp_type.is(py::type::of<PyRigidbodyProxy>())) {
		for (Entity e : p_self.view<Rigidbody>()) {
			out.push_back(e);
		}
	} else if (p_comp_type.is(py::type::of<PyMaterialProxy>())) {
		for (Entity e : p_self.view<MaterialComponent>()) {
			out.push_back(e);
		}
	} else {
		throw py::type_error("get_field/set_field supports TransformComponent, RigidbodyComponent, "
							 "and MaterialComponent");
	}
	return out;
}

py::object py_get_field(Registry& p_self, const py::handle& p_comp_type, const std::string& p_field,
		py::object p_entities_opt, const std::string& p_backend) {
	auto entities = collect_entities(p_self, p_comp_type, std::move(p_entities_opt));
	const size_t n = entities.size();

	if (p_comp_type.is(py::type::of<PyTransformProxy>())) {
		if (p_field != "position" && p_field != "rotation" && p_field != "scale") {
			throw py::value_error("Unknown TransformComponent field: " + p_field);
		}

		std::vector<float> buf(n * 3, 0.0f);

		for (size_t i = 0; i < n; ++i) {
			if (Transform* t = p_self.get<Transform>(entities[i])) {
				const gpukit::Vec3f& v = (p_field == "position") ? t->position
						: (p_field == "rotation")				 ? t->rotation
																 : t->scale;
				buf[i * 3 + 0] = v.x;
				buf[i * 3 + 1] = v.y;
				buf[i * 3 + 2] = v.z;
			}
		}

		const std::array<py::ssize_t, 2> shape = { static_cast<py::ssize_t>(n), 3 };

		return make_float32_array(buf, shape, p_backend);
	}

	if (p_comp_type.is(py::type::of<PyRigidbodyProxy>())) {
		if (p_field == "mass") {
			std::vector<float> buf(n, 0.0f);

			for (size_t i = 0; i < n; ++i) {
				if (Rigidbody* rb = p_self.get<Rigidbody>(entities[i])) {
					buf[i] = rb->mass;
				}
			}

			const std::array<py::ssize_t, 1> shape = { static_cast<py::ssize_t>(n) };

			return make_float32_array(buf, shape, p_backend);
		}

		if (p_field != "velocity" && p_field != "force_acc") {
			throw py::value_error("Unknown RigidbodyComponent field: " + p_field);
		}

		std::vector<float> buf(n * 3, 0.0f);

		for (size_t i = 0; i < n; ++i) {
			if (Rigidbody* rb = p_self.get<Rigidbody>(entities[i])) {
				const gpukit::Vec3f& v = (p_field == "velocity") ? rb->velocity : rb->force_acc;
				buf[i * 3 + 0] = v.x;
				buf[i * 3 + 1] = v.y;
				buf[i * 3 + 2] = v.z;
			}
		}

		const std::array<py::ssize_t, 2> shape = { static_cast<py::ssize_t>(n), 3 };

		return make_float32_array(buf, shape, p_backend);
	}

	if (p_comp_type.is(py::type::of<PyMaterialProxy>())) {
		if (p_field != "base_color") {
			throw py::value_error("Unknown MaterialComponent field: " + p_field);
		}

		std::vector<float> buf(n * 4, 1.0f);

		for (size_t i = 0; i < n; ++i) {
			if (MaterialComponent* mat = p_self.get<MaterialComponent>(entities[i])) {
				buf[i * 4 + 0] = mat->base_color.r;
				buf[i * 4 + 1] = mat->base_color.g;
				buf[i * 4 + 2] = mat->base_color.b;
				buf[i * 4 + 3] = mat->base_color.a;
			}
		}

		const std::array<py::ssize_t, 2> shape = { static_cast<py::ssize_t>(n), 4 };

		return make_float32_array(buf, shape, p_backend);
	}

	throw py::type_error("Unsupported component type for get_field");
}

void py_set_field(Registry& p_self, const py::handle& p_comp_type, const std::string& p_field,
		py::object p_array_obj, py::object p_entities_opt) {
	auto entities = collect_entities(p_self, p_comp_type, std::move(p_entities_opt));
	auto view = as_contiguous_float32(std::move(p_array_obj));
	const std::span<const float> data = view.span();
	const size_t n = std::min<size_t>(entities.size(), static_cast<size_t>(view.info.shape[0]));

	if (p_comp_type.is(py::type::of<PyTransformProxy>())) {
		if (view.info.ndim != 2 || view.info.shape[1] != 3) {
			throw py::value_error("TransformComponent field array must have shape (N, 3)");
		}

		if (p_field != "position" && p_field != "rotation" && p_field != "scale") {
			throw py::value_error("Unknown TransformComponent field: " + p_field);
		}

		for (size_t i = 0; i < n; ++i) {
			if (Transform* t = p_self.get<Transform>(entities[i])) {
				gpukit::Vec3f& v = (p_field == "position") ? t->position
						: (p_field == "rotation")		   ? t->rotation
														   : t->scale;
				v.x = data[i * 3 + 0];
				v.y = data[i * 3 + 1];
				v.z = data[i * 3 + 2];
			}
		}

		return;
	}

	if (p_comp_type.is(py::type::of<PyRigidbodyProxy>())) {
		if (p_field == "mass") {
			if (view.info.ndim != 1) {
				throw py::value_error("RigidbodyComponent mass array must have shape (N,)");
			}

			for (size_t i = 0; i < n; ++i) {
				if (Rigidbody* rb = p_self.get<Rigidbody>(entities[i])) {
					rb->mass = data[i];
				}
			}

			return;
		}

		if (view.info.ndim != 2 || view.info.shape[1] != 3) {
			throw py::value_error("RigidbodyComponent vector field must have shape (N, 3)");
		}

		if (p_field != "velocity" && p_field != "force_acc") {
			throw py::value_error("Unknown RigidbodyComponent field: " + p_field);
		}

		for (size_t i = 0; i < n; ++i) {
			if (Rigidbody* rb = p_self.get<Rigidbody>(entities[i])) {
				gpukit::Vec3f& v = (p_field == "velocity") ? rb->velocity : rb->force_acc;
				v.x = data[i * 3 + 0];
				v.y = data[i * 3 + 1];
				v.z = data[i * 3 + 2];
			}
		}

		return;
	}

	if (p_comp_type.is(py::type::of<PyMaterialProxy>())) {
		if (p_field != "base_color" || view.info.ndim != 2 || view.info.shape[1] != 4) {
			throw py::value_error("MaterialComponent base_color array must have shape (N, 4)");
		}

		for (size_t i = 0; i < n; ++i) {
			if (MaterialComponent* mat = p_self.get<MaterialComponent>(entities[i])) {
				mat->base_color = gpukit::Color(
						data[i * 4 + 0], data[i * 4 + 1], data[i * 4 + 2], data[i * 4 + 3]);
			}
		}

		return;
	}

	throw py::type_error("Unsupported component type for set_field");
}

} // namespace

void bind_ecs(py::module_& m) {
	m.def("set_array_backend", &set_array_backend, py::arg("backend"));
	m.def("get_array_backend", &get_array_backend);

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
			.def(
					"spawn_batch",
					[](Registry& self, uint32_t count) {
						std::vector<Entity> out;
						out.reserve(count);
						for (uint32_t i = 0; i < count; ++i) {
							out.push_back(self.spawn());
						}
						return out;
					},
					py::arg("count"))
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
			.def("add_component", &py_add_component, py::arg("entity"), py::arg("component_type"))
			.def(
					"add_components",
					[](Registry& self, const std::vector<Entity>& entities,
							const py::handle& comp_type) {
						for (Entity e : entities) {
							py_add_component(self, e, comp_type);
						}
					},
					py::arg("entities"), py::arg("component_type"))
			.def("get_component", &py_get_component, py::arg("entity"), py::arg("component_type"))
			.def("has_component", &py_has_component, py::arg("entity"), py::arg("component_type"))
			.def("remove_component", &py_remove_component, py::arg("entity"),
					py::arg("component_type"))
			.def("get_field", &py_get_field, py::arg("component_type"), py::arg("field"),
					py::arg("entities") = py::none(), py::arg("backend") = "")
			.def("set_field", &py_set_field, py::arg("component_type"), py::arg("field"),
					py::arg("values"), py::arg("entities") = py::none());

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

} // namespace glsim
