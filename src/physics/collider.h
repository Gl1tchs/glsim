#pragma once

#include "gpukit/vector.h"

namespace glsim {

enum class ColliderType : uint32_t {
	SPHERE = 0,
	BOX = 1,
	PLANE = 2,
};

struct Collider {
	ColliderType type = ColliderType::SPHERE;
	gpukit::Vec3f offset = gpukit::Vec3f::zero();

	// Sphere
	float radius = 0.5f;

	// Box (half-extents in local space, scaled by Transform::scale)
	gpukit::Vec3f half_extents = gpukit::Vec3f(0.5f);

	// Infinite plane (normal and signed offset along normal)
	gpukit::Vec3f plane_normal = gpukit::Vec3f::up();
	float plane_distance = 0.0f;

	bool is_trigger = false;

	static Collider sphere(
			float radius = 0.5f, const gpukit::Vec3f& offset = gpukit::Vec3f::zero()) {
		Collider c;
		c.type = ColliderType::SPHERE;
		c.radius = radius;
		c.offset = offset;
		return c;
	}

	static Collider box(const gpukit::Vec3f& half_extents = gpukit::Vec3f(0.5f),
			const gpukit::Vec3f& offset = gpukit::Vec3f::zero()) {
		Collider c;
		c.type = ColliderType::BOX;
		c.half_extents = half_extents;
		c.offset = offset;
		return c;
	}

	static Collider plane(
			const gpukit::Vec3f& normal = gpukit::Vec3f::up(), float distance = 0.0f) {
		Collider c;
		c.type = ColliderType::PLANE;
		c.plane_normal = normal.normalize();
		c.plane_distance = distance;
		return c;
	}
};

} //namespace glsim
