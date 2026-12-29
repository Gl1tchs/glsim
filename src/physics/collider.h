#pragma once

#include "gpukit/vector.h"

#include <cstdint>

namespace glsim {

enum class ColliderType : uint32_t {
	SPHERE = 0,
	BOX = 1,
	PLANE = 2,
	CAPSULE = 3,
	CYLINDER = 4,
};

struct Collider {
	ColliderType type = ColliderType::SPHERE;
	gpukit::Vec3f offset = gpukit::Vec3f::zero();

	// Sphere / Capsule / Cylinder
	float radius = 0.5f;

	// Capsule / Cylinder (half-height of the cylindrical section)
	float half_height = 0.5f;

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

	static Collider capsule(float radius = 0.5f, float half_height = 0.5f,
			const gpukit::Vec3f& offset = gpukit::Vec3f::zero()) {
		Collider c;
		c.type = ColliderType::CAPSULE;
		c.radius = radius;
		c.half_height = half_height;
		c.offset = offset;
		return c;
	}

	static Collider cylinder(float radius = 0.5f, float half_height = 0.5f,
			const gpukit::Vec3f& offset = gpukit::Vec3f::zero()) {
		Collider c;
		c.type = ColliderType::CYLINDER;
		c.radius = radius;
		c.half_height = half_height;
		c.offset = offset;
		return c;
	}
};

} //namespace glsim
