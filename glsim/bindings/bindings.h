#pragma once

#include <pybind11/pybind11.h>

namespace glsim {

namespace py = pybind11;

void bind_math(py::module_& m);
void bind_components(py::module_& m);
void bind_ecs(py::module_& m);
void bind_systems(py::module_& m);
void bind_input(py::module_& m);

void cleanup_input_subscriptions();

} // namespace glsim
