#pragma once

#include <pybind11/pybind11.h>

#include <span>
#include <string>
#include <string_view>

namespace glsim {

namespace py = pybind11;

struct Float32ArrayView {
	py::object owner; // Keeps converted/evaluated Python buffer alive
	py::buffer_info info;

	std::span<const float> span() const {
		return { static_cast<const float*>(info.ptr), static_cast<size_t>(info.size) };
	}
};

/**
 * Accepts MLX arrays, NumPy arrays, or any Python buffer-protocol object and
 * returns a contiguous float32 view (zero-copy when already contiguous float32).
 */
Float32ArrayView as_contiguous_float32(py::object p_obj);

py::object make_float32_array(std::span<const float> p_data, std::span<const py::ssize_t> p_shape,
		std::string_view p_backend_opt = "");

void set_array_backend(std::string_view p_backend);
std::string get_array_backend();

} // namespace glsim
