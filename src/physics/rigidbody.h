#pragma once

#include "gpukit/vector.h"

namespace glsim {

struct Rigidbody {
	float mass = 1.0f;
	gpukit::Vec3f velocity = gpukit::Vec3f::zero();
	gpukit::Vec3f force_acc = gpukit::Vec3f::zero();
	float linear_damping = 0.01f;

	gpukit::Vec3f angular_velocity = gpukit::Vec3f::zero();
	gpukit::Vec3f torque_acc = gpukit::Vec3f::zero();
	float angular_damping = 0.05f;

	float restitution = 0.5f;
	float friction = 0.4f;

	bool is_static = false;
	bool use_gravity = true;

	float get_inverse_mass() const;

	void add_force(const gpukit::Vec3f& force);
	void add_impulse(const gpukit::Vec3f& impulse);
	void add_torque(const gpukit::Vec3f& torque);
};

} //namespace glsim
