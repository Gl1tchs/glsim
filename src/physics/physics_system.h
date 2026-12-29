#pragma once

#include "core/gpu_context.h"
#include "core/system.h"
#include "gpukit/vector.h"
#include "physics/constraints.h"

#include <memory>
#include <optional>
#include <vector>

namespace glsim {

struct ContactEvent {
	Entity entity_a = INVALID_ENTITY_ID;
	Entity entity_b = INVALID_ENTITY_ID;
	gpukit::Vec3f point = gpukit::Vec3f::zero();
	gpukit::Vec3f normal = gpukit::Vec3f::zero();
	float penetration = 0.0f;
	bool is_trigger = false;
};

struct RaycastHit {
	Entity entity = INVALID_ENTITY_ID;
	gpukit::Vec3f point = gpukit::Vec3f::zero();
	gpukit::Vec3f normal = gpukit::Vec3f::zero();
	float distance = 0.0f;
};

class PhysicsSystem : public System {
public:
	PhysicsSystem();
	PhysicsSystem(GpuContext& ctx);
	virtual ~PhysicsSystem();

	void on_init(Registry& registry) override;
	void on_update(Registry& registry, float dt) override;
	void on_destroy(Registry& registry) override;

	void set_gravity(const gpukit::Vec3f& gravity);
	const gpukit::Vec3f& get_gravity() const;

	void set_fixed_timestep(float fixed_dt);
	float get_fixed_timestep() const;

	void set_collision_steps(int steps);
	int get_collision_steps() const;

	const std::vector<ContactEvent>& get_contacts() const;

	std::optional<RaycastHit> raycast(const gpukit::Vec3f& origin, const gpukit::Vec3f& direction,
			float max_distance = 1000.0f) const;

	ConstraintHandle add_fixed_constraint(Registry& registry, const FixedConstraintDesc& desc);
	ConstraintHandle add_point_constraint(Registry& registry, const PointConstraintDesc& desc);
	ConstraintHandle add_hinge_constraint(Registry& registry, const HingeConstraintDesc& desc);
	ConstraintHandle add_slider_constraint(Registry& registry, const SliderConstraintDesc& desc);
	ConstraintHandle add_distance_constraint(
			Registry& registry, const DistanceConstraintDesc& desc);
	ConstraintHandle add_cone_constraint(Registry& registry, const ConeConstraintDesc& desc);

	bool remove_constraint(ConstraintHandle handle);
	void clear_constraints();
	size_t get_constraint_count() const;

private:
	struct Impl;
	std::unique_ptr<Impl> _impl;

	gpukit::Vec3f _gravity = gpukit::Vec3f(0.0f, -9.81f, 0.0f);
	float _fixed_dt = 1.0f / 60.0f;
	float _accumulator = 0.0f;
	int _collision_steps = 1;
	std::vector<ContactEvent> _contacts;
};

} //namespace glsim
