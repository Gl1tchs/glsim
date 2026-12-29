#include "bindings.h"
#include "gpukit/color.h"
#include "gpukit/matrix.h"
#include "gpukit/vector.h"

#include <pybind11/operators.h>

#include <cstdint>
#include <format>
#include <type_traits>

namespace glsim {

namespace {

template <typename Vec, typename Scalar>
py::class_<Vec> bind_vec_common(py::module_& m, const char* p_name) {
	auto cls = py::class_<Vec>(m, p_name)
					   .def(py::init<>())
					   .def(py::init<Scalar>())
					   .def(py::self + py::self)
					   .def(py::self - py::self)
					   .def(py::self * Scalar())
					   .def(py::self == py::self)
					   .def_static("zero", &Vec::zero)
					   .def_static("one", &Vec::one);

	if constexpr (std::is_floating_point_v<Scalar>) {
		cls.def("dot", &Vec::dot)
				.def("length", &Vec::length)
				.def("length_sq", &Vec::length_sq)
				.def("normalize", &Vec::normalize)
				.def(-py::self)
				.def(py::self / Scalar());
	}

	return cls;
}

template <typename Vec, typename Scalar>
py::class_<Vec> bind_vec2(py::module_& m, const char* p_name) {
	return bind_vec_common<Vec, Scalar>(m, p_name)
			.def(py::init<Scalar, Scalar>())
			.def_readwrite("x", &Vec::x)
			.def_readwrite("y", &Vec::y)
			.def("__repr__",
					[p_name](const Vec& v) { return std::format("{}({}, {})", p_name, v.x, v.y); });
}

template <typename Vec, typename Scalar>
py::class_<Vec> bind_vec3(py::module_& m, const char* p_name) {
	return bind_vec_common<Vec, Scalar>(m, p_name)
			.def(py::init<Scalar, Scalar, Scalar>())
			.def_readwrite("x", &Vec::x)
			.def_readwrite("y", &Vec::y)
			.def_readwrite("z", &Vec::z)
			.def("__repr__", [p_name](const Vec& v) {
				return std::format("{}({}, {}, {})", p_name, v.x, v.y, v.z);
			});
}

template <typename Vec, typename Scalar>
py::class_<Vec> bind_vec4(py::module_& m, const char* p_name) {
	return bind_vec_common<Vec, Scalar>(m, p_name)
			.def(py::init<Scalar, Scalar, Scalar, Scalar>())
			.def_readwrite("x", &Vec::x)
			.def_readwrite("y", &Vec::y)
			.def_readwrite("z", &Vec::z)
			.def_readwrite("w", &Vec::w)
			.def("__repr__", [p_name](const Vec& v) {
				return std::format("{}({}, {}, {}, {})", p_name, v.x, v.y, v.z, v.w);
			});
}

} // namespace

void bind_math(py::module_& m) {
	bind_vec2<gpukit::Vec2u, uint32_t>(m, "Vec2u");

	bind_vec2<gpukit::Vec2f, float>(m, "Vec2f")
			.def_static("right", &gpukit::Vec2f::right)
			.def_static("up", &gpukit::Vec2f::up);

	bind_vec3<gpukit::Vec3u, uint32_t>(m, "Vec3u");

	bind_vec3<gpukit::Vec3f, float>(m, "Vec3f")
			.def("cross", &gpukit::Vec3f::cross)
			.def_static("right", &gpukit::Vec3f::right)
			.def_static("up", &gpukit::Vec3f::up)
			.def_static("forward", &gpukit::Vec3f::forward);

	bind_vec4<gpukit::Vec4f, float>(m, "Vec4f");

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

} // namespace glsim
