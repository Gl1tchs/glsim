#pragma once

#include "core/gpu_context.h"
#include "core/system.h"
#include "gpukit/vector.h"

namespace glsim {

class PhysicsSystem : public System {
public:
	PhysicsSystem();
	PhysicsSystem(GpuContext& ctx);
	virtual ~PhysicsSystem() = default;

	void on_init(Registry& registry) override;
	void on_update(Registry& registry, float dt) override;
	void on_destroy(Registry& registry) override;

	void set_gravity(const gpukit::Vec3f& gravity);
	const gpukit::Vec3f& get_gravity() const;

	void set_fixed_timestep(float fixed_dt);
	float get_fixed_timestep() const;

private:
	struct Contact {
		Entity entity_a;
		Entity entity_b;
		gpukit::Vec3f normal; // Points from A to B
		float penetration = 0.0f;
	};

	void _step(Registry& registry, float ts);
	void _integration_phase(Registry& registry, float ts);
	void _collision_phase(Registry& registry);
	void _resolve_contact(Registry& registry, const Contact& contact);

private:
	gpukit::Vec3f _gravity = gpukit::Vec3f(0.0f, -9.81f, 0.0f);
	float _fixed_dt = 1.0f / 60.0f;
	float _accumulator = 0.0f;
};

} //namespace glsim
