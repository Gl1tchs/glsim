#include "graphics/camera.h"

namespace glsim {

OrthographicCamera::OrthographicCamera() : Camera() {
	near_clip = -1.0f;
	far_clip = 1.0f;
}

gpukit::Mat4 OrthographicCamera::get_view_matrix(const Transform& transform) const {
	return transform.to_mat4().inverse();
}

gpukit::Mat4 OrthographicCamera::get_projection_matrix() const {
	gpukit::Mat4 proj = gpukit::Mat4::ortho(-aspect_ratio * zoom_level, aspect_ratio * zoom_level,
			-zoom_level, zoom_level, near_clip, far_clip);

	// invert the Y direction on projection matrix so that we are more similar
	// to opengl and gltf axis
	proj[1][1] *= -1;

	return proj;
}

PerspectiveCamera::PerspectiveCamera() : Camera() {
	near_clip = 0.01f;
	far_clip = 10000.0f;
}

gpukit::Mat4 PerspectiveCamera::get_view_matrix(const Transform& transform) const {
	return gpukit::Mat4::look_at(
			transform.position, transform.position + transform.get_forward(), transform.get_up());
}

gpukit::Mat4 PerspectiveCamera::get_projection_matrix() const {
	gpukit::Mat4 proj = gpukit::Mat4::perspective(
			gpukit::math::as_radians(fov), aspect_ratio, near_clip, far_clip);

	// invert the Y direction on projection matrix so that we are more similar
	// to opengl and gltf axis
	proj[1][1] *= -1;

	return proj;
}

} //namespace glsim
