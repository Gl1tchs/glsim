#include "physics/rigidbody.h"

namespace glsim {

MotionType Rigidbody::get_effective_motion_type() const {
	if (is_static || motion_type == MotionType::STATIC) {
		return MotionType::STATIC;
	}
	if (motion_type == MotionType::KINEMATIC) {
		return MotionType::KINEMATIC;
	}
	if (mass <= 0.0f) {
		return MotionType::STATIC;
	}
	return MotionType::DYNAMIC;
}

float Rigidbody::get_inverse_mass() const {
	if (get_effective_motion_type() != MotionType::DYNAMIC) {
		return 0.0f;
	}
	return 1.0f / mass;
}

void Rigidbody::add_force(const gpukit::Vec3f& force) { force_acc += force; }

void Rigidbody::add_force_at_position(
		const gpukit::Vec3f& force, const gpukit::Vec3f& world_point) {
	positioned_forces.push_back({ force, world_point });
}

void Rigidbody::add_impulse(const gpukit::Vec3f& impulse) {
	const float inv_mass = get_inverse_mass();
	if (inv_mass > 0.0f) {
		velocity += impulse * inv_mass;
	}
}

void Rigidbody::add_impulse_at_position(
		const gpukit::Vec3f& impulse, const gpukit::Vec3f& world_point) {
	if (get_effective_motion_type() == MotionType::DYNAMIC) {
		positioned_impulses.push_back({ impulse, world_point });
	}
}

void Rigidbody::add_torque(const gpukit::Vec3f& torque) { torque_acc += torque; }

void Rigidbody::add_angular_impulse(const gpukit::Vec3f& impulse) {
	if (get_effective_motion_type() == MotionType::DYNAMIC) {
		angular_impulse_acc += impulse;
	}
}

} //namespace glsim
