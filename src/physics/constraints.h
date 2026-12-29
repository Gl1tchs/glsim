#pragma once

#include "core/registry.h"
#include "gpukit/vector.h"

#include <cstdint>
#include <numbers>

namespace glsim {

using ConstraintHandle = uint64_t;
inline constexpr ConstraintHandle INVALID_CONSTRAINT_HANDLE = 0;

enum class ConstraintType : uint32_t {
	FIXED = 0,
	POINT = 1,
	HINGE = 2,
	SLIDER = 3,
	DISTANCE = 4,
	CONE = 5,
};

struct FixedConstraintDesc {
	Entity entity_a = INVALID_ENTITY_ID;
	Entity entity_b = INVALID_ENTITY_ID;
	bool auto_detect_point = true;
	gpukit::Vec3f point = gpukit::Vec3f::zero();
};

struct PointConstraintDesc {
	Entity entity_a = INVALID_ENTITY_ID;
	Entity entity_b = INVALID_ENTITY_ID;
	gpukit::Vec3f point = gpukit::Vec3f::zero();
};

struct HingeConstraintDesc {
	Entity entity_a = INVALID_ENTITY_ID;
	Entity entity_b = INVALID_ENTITY_ID;
	gpukit::Vec3f point = gpukit::Vec3f::zero();
	gpukit::Vec3f hinge_axis = gpukit::Vec3f::up();
	float limits_min = -std::numbers::pi_v<float>;
	float limits_max = std::numbers::pi_v<float>;
	float max_friction_torque = 0.0f;
};

struct SliderConstraintDesc {
	Entity entity_a = INVALID_ENTITY_ID;
	Entity entity_b = INVALID_ENTITY_ID;
	gpukit::Vec3f slider_axis = gpukit::Vec3f::right();
	float limits_min = -1e6f;
	float limits_max = 1e6f;
	float max_friction_force = 0.0f;
};

struct DistanceConstraintDesc {
	Entity entity_a = INVALID_ENTITY_ID;
	Entity entity_b = INVALID_ENTITY_ID;
	gpukit::Vec3f point_a = gpukit::Vec3f::zero();
	gpukit::Vec3f point_b = gpukit::Vec3f::zero();
	float min_distance = -1.0f; // < 0: auto-compute from initial distance
	float max_distance = -1.0f; // < 0: auto-compute from initial distance
	float spring_frequency = 0.0f; // Hz (> 0 enables soft spring)
	float spring_damping = 0.0f; // damping ratio [0, 1]
};

struct ConeConstraintDesc {
	Entity entity_a = INVALID_ENTITY_ID;
	Entity entity_b = INVALID_ENTITY_ID;
	gpukit::Vec3f point = gpukit::Vec3f::zero();
	gpukit::Vec3f twist_axis = gpukit::Vec3f::up();
	float half_cone_angle = 0.5f; // radians
};

} //namespace glsim
