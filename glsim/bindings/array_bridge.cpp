#include "array_bridge.h"

#include <string>
#include <utility>

namespace glsim {

namespace {

std::string s_array_backend = "auto";

std::string resolve_array_backend(std::string_view p_requested) {
	const std::string_view choice =
			p_requested.empty() ? std::string_view(s_array_backend) : p_requested;
	if (choice == "mlx" || choice == "numpy") {
		return std::string(choice);
	}

	try {
		py::module_::import("mlx.core");
		return "mlx";
	} catch (const py::error_already_set&) {
		return "numpy";
	}
}

bool is_c_contiguous(const py::buffer_info& p_info) {
	if (p_info.ndim <= 1) {
		return p_info.ndim == 0 || p_info.strides[0] == p_info.itemsize;
	}

	py::ssize_t expected = p_info.itemsize;

	for (py::ssize_t i = p_info.ndim - 1; i >= 0; --i) {
		if (p_info.shape[i] > 1 && p_info.strides[i] != expected) {
			return false;
		}
		expected *= p_info.shape[i];
	}

	return true;
}

} // namespace

void set_array_backend(std::string_view p_backend) {
	if (p_backend != "auto" && p_backend != "mlx" && p_backend != "numpy") {
		throw py::value_error("array backend must be 'auto', 'mlx', or 'numpy'");
	}
	s_array_backend = std::string(p_backend);
}

std::string get_array_backend() { return resolve_array_backend(""); }

py::object make_float32_array(std::span<const float> p_data, std::span<const py::ssize_t> p_shape,
		std::string_view p_backend_opt) {
	const std::string backend = resolve_array_backend(p_backend_opt);
	const auto bytes = std::as_bytes(p_data);
	py::bytes raw(reinterpret_cast<const char*>(bytes.data()), bytes.size());

	py::tuple py_shape(p_shape.size());
	for (size_t i = 0; i < p_shape.size(); ++i) {
		py_shape[i] = p_shape[i];
	}

	if (backend == "mlx") {
		py::module_ mx = py::module_::import("mlx.core");
		py::module_ arr_mod = py::module_::import("array");
		py::object f_arr = arr_mod.attr("array")("f", raw);
		return mx.attr("array")(f_arr, mx.attr("float32")).attr("reshape")(py_shape);
	}

	py::module_ np = py::module_::import("numpy");
	return np.attr("frombuffer")(raw, np.attr("float32")).attr("copy")().attr("reshape")(py_shape);
}

Float32ArrayView as_contiguous_float32(py::object p_obj) {
	const std::string mod = py::str(py::type::of(p_obj).attr("__module__"));

	// Handle MLX arrays directly (evaluate lazy graph & ensure float32 contiguous)
	if (mod.starts_with("mlx")) {
		py::module_ mx = py::module_::import("mlx.core");
		py::object f32 = mx.attr("float32");

		if (!py::object(p_obj.attr("dtype")).equal(f32)) {
			p_obj = p_obj.attr("astype")(f32);
		}

		mx.attr("eval")(p_obj);

		py::buffer buf = py::cast<py::buffer>(p_obj);
		py::buffer_info info = buf.request();

		if (!is_c_contiguous(info)) {
			p_obj = mx.attr("contiguous")(p_obj);
			mx.attr("eval")(p_obj);
			buf = py::cast<py::buffer>(p_obj);
			info = buf.request();
		}

		return { std::move(p_obj), std::move(info) };
	}

	// Fast path: already a contiguous float32 buffer (NumPy, memoryview, array.array, etc.)
	if (py::isinstance<py::buffer>(p_obj)) {
		py::buffer buf = py::cast<py::buffer>(p_obj);
		py::buffer_info info = buf.request();

		if (info.format == py::format_descriptor<float>::format() && is_c_contiguous(info)) {
			return { std::move(p_obj), std::move(info) };
		}
	}

	// Fallback: convert via NumPy if available (handles float64, non-contiguous slices, lists)
	py::module_ np = py::module_::import("numpy");
	p_obj = np.attr("ascontiguousarray")(p_obj, np.attr("float32"));
	py::buffer buf = py::cast<py::buffer>(p_obj);

	return { std::move(p_obj), buf.request() };
}

} // namespace glsim
