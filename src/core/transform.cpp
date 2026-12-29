#include "core/transform.h"

namespace glsim {

void Transform::translate(const gpukit::Vec3f& translation) { position = position + translation; }

void Transform::rotate(const float angle, const gpukit::Vec3f& axis) {
	rotation = rotation + (axis * angle);
}

gpukit::Vec3f Transform::get_forward() const {
	const gpukit::Mat4 rot_mat = gpukit::Mat4::from_euler_angles(rotation);
	return gpukit::Vec3f(rot_mat * gpukit::Vec3f::forward()).normalize();
}

gpukit::Vec3f Transform::get_right() const {
	const gpukit::Mat4 rot_mat = gpukit::Mat4::from_euler_angles(rotation);
	return gpukit::Vec3f(rot_mat * gpukit::Vec3f::right()).normalize();
}

gpukit::Vec3f Transform::get_up() const {
	const gpukit::Mat4 rot_mat = gpukit::Mat4::from_euler_angles(rotation);
	return gpukit::Vec3f(rot_mat * gpukit::Vec3f::up()).normalize();
}

gpukit::Mat4 Transform::to_mat4() const {
	const gpukit::Mat4 mat_T = gpukit::Mat4::translate(position);
	const gpukit::Mat4 mat_R = gpukit::Mat4::from_euler_angles(rotation);
	const gpukit::Mat4 mat_S = gpukit::Mat4::scale(scale);
	return mat_T * mat_R * mat_S;
}

} //namespace glsim
