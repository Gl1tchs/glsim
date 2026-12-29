#pragma once

#include <pybind11/pybind11.h>

#include <string>
#include <vector>

namespace glsim {

namespace py = pybind11;

struct Float32ArrayView {
	py::object owner; // Keeps converted/evaluated Python buffer alive
	py::buffer_info info;

	const float* data() const { return static_cast<const float*>(info.ptr); }
};

/**
 * Accepts MLX arrays, NumPy arrays, or any Python buffer-protocol object and
 * returns a contiguous float32 view (zero-copy when already contiguous float32).
 */
Float32ArrayView as_contiguous_float32(py::object p_obj);

py::object make_float32_array(const std::vector<float>& p_data,
		const std::vector<py::ssize_t>& p_shape, const std::string& p_backend_opt = "");

void set_array_backend(const std::string& p_backend);
std::string get_array_backend();

} // namespace glsim
