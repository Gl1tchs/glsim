/**
 * @file transform.h
 */

#pragma once

#include "gpukit/matrix.h"
#include "gpukit/vector.h"

namespace glsim {

struct Transform {
	gpukit::Vec3f position = gpukit::Vec3f::zero();
	gpukit::Vec3f rotation = gpukit::Vec3f::zero();
	gpukit::Vec3f scale = gpukit::Vec3f::one();

	void translate(const gpukit::Vec3f& translation);

	void rotate(float angle, const gpukit::Vec3f& axis);

	gpukit::Vec3f get_forward() const;
	gpukit::Vec3f get_right() const;
	gpukit::Vec3f get_up() const;

	gpukit::Mat4 to_mat4() const;
};

inline constexpr Transform DEFAULT_TRANSFORM{};

} //namespace glsim
