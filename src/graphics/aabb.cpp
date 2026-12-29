#include "graphics/aabb.h"

#include "gpukit/math.h"

namespace glsim {

Frustum Frustum::from_view_proj(const gpukit::Mat4& view_proj) {
	Frustum frustum;

	// Transpose because matrices are column-major
	gpukit::Mat4 m = view_proj.transpose();

	// Left
	frustum.planes[0] = m[3] + m[0];
	// Right
	frustum.planes[1] = m[3] - m[0];
	// Bottom
	frustum.planes[2] = m[3] + m[1];
	// Top
	frustum.planes[3] = m[3] - m[1];
	// Near
	frustum.planes[4] = m[3] + m[2];
	// Far
	frustum.planes[5] = m[3] - m[2];

	// Normalize
	for (int i = 0; i < 6; ++i) {
		float length = gpukit::Vec3f(frustum.planes[i]).length();
		if (length > 0.0f) {
			frustum.planes[i] /= length;
		}
	}

	return frustum;
}

bool AABB::is_inside_frustum(const Frustum& frustum) const {
	for (int i = 0; i < 6; ++i) {
		const gpukit::Vec4f& plane = frustum.planes[i];

		// Calculate the positive vertex (furthest point in direction of normal)
		gpukit::Vec3f p = {
			plane.x >= 0 ? max.x : min.x,
			plane.y >= 0 ? max.y : min.y,
			plane.z >= 0 ? max.z : min.z,
		};

		// Plane equation: ax + by + cz + d > 0 is inside
		if (gpukit::Vec3f(plane).dot(p) + plane.w < 0) {
			// fully outside
			return false;
		}
	}
	return true;
}

AABB AABB::transform(const gpukit::Mat4& transform) const {
	// Transform 8 corners and re-construct AABB
	gpukit::Vec3f corners[8] = {
		{ min.x, min.y, min.z },
		{ max.x, min.y, min.z },
		{ min.x, max.y, min.z },
		{ min.x, min.y, max.z },
		{ max.x, max.y, min.z },
		{ max.x, min.y, max.z },
		{ min.x, max.y, max.z },
		{ max.x, max.y, max.z },
	};

	AABB result = {
		.min = gpukit::Vec3f(std::numeric_limits<float>::max()),
		.max = gpukit::Vec3f(std::numeric_limits<float>::lowest()),
	};

	for (int i = 0; i < 8; ++i) {
		const gpukit::Vec3f transformed =
				gpukit::Vec3f(transform * gpukit::Vec4f(corners[i], 1.0f));
		result.min = gpukit::math::min(result.min, transformed);
		result.max = gpukit::math::max(result.max, transformed);
	}

	return result;
}

} //namespace glsim
