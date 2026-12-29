#pragma once

#include "gpukit/matrix.h"
#include "gpukit/vector.h"

namespace glsim {

struct Frustum {
	gpukit::Vec4f planes[6]; // left, right, bottom, top, near, far

	static Frustum from_view_proj(const gpukit::Mat4& view_proj);
};

struct AABB {
	gpukit::Vec3f min;
	gpukit::Vec3f max;

	bool is_inside_frustum(const Frustum& frustum) const;

	AABB transform(const gpukit::Mat4& transform) const;
};

} //namespace glsim
