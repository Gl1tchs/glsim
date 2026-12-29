#pragma once

#include "gpukit/vector.h"

#include <cstdint>
#include <vector>

namespace glsim {

enum class MotionType : uint32_t {
	DYNAMIC = 0,
	KINEMATIC = 1,
	STATIC = 2,
};

struct Rigidbody {
	struct PositionedVector {
		gpukit::Vec3f vector = gpukit::Vec3f::zero();
		gpukit::Vec3f point = gpukit::Vec3f::zero();
	};

	MotionType motion_type = MotionType::DYNAMIC;

	float mass = 1.0f;
	gpukit::Vec3f velocity = gpukit::Vec3f::zero();
	gpukit::Vec3f force_acc = gpukit::Vec3f::zero();
	float linear_damping = 0.01f;

	gpukit::Vec3f angular_velocity = gpukit::Vec3f::zero(); // radians/sec
	gpukit::Vec3f torque_acc = gpukit::Vec3f::zero();
	gpukit::Vec3f angular_impulse_acc = gpukit::Vec3f::zero();
	float angular_damping = 0.05f;

	float restitution = 0.5f;
	float friction = 0.4f;
	float gravity_factor = 1.0f;

	bool is_static = false;
	bool use_gravity = true;
	bool allow_sleeping = true;
	bool use_ccd = false;

	bool lock_position_x = false;
	bool lock_position_y = false;
	bool lock_position_z = false;
	bool lock_rotation_x = false;
	bool lock_rotation_y = false;
	bool lock_rotation_z = false;

	std::vector<PositionedVector> positioned_forces;
	std::vector<PositionedVector> positioned_impulses;

	MotionType get_effective_motion_type() const;
	float get_inverse_mass() const;

	void add_force(const gpukit::Vec3f& force);
	void add_force_at_position(const gpukit::Vec3f& force, const gpukit::Vec3f& world_point);
	void add_impulse(const gpukit::Vec3f& impulse);
	void add_impulse_at_position(const gpukit::Vec3f& impulse, const gpukit::Vec3f& world_point);
	void add_torque(const gpukit::Vec3f& torque);
	void add_angular_impulse(const gpukit::Vec3f& impulse);
};

} //namespace glsim
