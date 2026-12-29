#include "physics/rigidbody.h"

namespace glsim {

float Rigidbody::get_inverse_mass() const {
	if (is_static || mass <= 0.0f) {
		return 0.0f;
	}
	return 1.0f / mass;
}

void Rigidbody::add_force(const gpukit::Vec3f& force) { force_acc += force; }

void Rigidbody::add_impulse(const gpukit::Vec3f& impulse) {
	const float inv_mass = get_inverse_mass();
	if (inv_mass > 0.0f) {
		velocity += impulse * inv_mass;
	}
}

void Rigidbody::add_torque(const gpukit::Vec3f& torque) { torque_acc += torque; }

} //namespace glsim
