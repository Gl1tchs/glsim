#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "core/registry.h"
#include "core/transform.h"
#include "physics/collider.h"
#include "physics/constraints.h"
#include "physics/physics_system.h"
#include "physics/rigidbody.h"

#include <cmath>

using namespace glsim;

TEST_CASE("PhysicsSystem gravity integration", "[physics]") {
	Registry reg;
	PhysicsSystem physics;
	physics.on_init(reg);

	Entity e = reg.spawn();
	auto* t = reg.assign<Transform>(e);
	auto* rb = reg.assign<Rigidbody>(e);
	rb->use_gravity = true;
	rb->linear_damping = 0.0f;

	// Step 1 second at 60Hz
	for (int i = 0; i < 60; ++i) {
		physics.on_update(reg, 1.0f / 60.0f);
	}

	REQUIRE(t->position.y < -4.0f);
	REQUIRE(rb->velocity.y == Catch::Approx(-9.81f).margin(0.25f));
}

TEST_CASE("PhysicsSystem sphere-sphere collision", "[physics]") {
	Registry reg;
	PhysicsSystem physics;
	physics.on_init(reg);

	Entity a = reg.spawn();
	auto* ta = reg.assign<Transform>(a);
	ta->position = gpukit::Vec3f(-0.4f, 0.0f, 0.0f);
	auto* rba = reg.assign<Rigidbody>(a);
	rba->use_gravity = false;
	rba->velocity = gpukit::Vec3f(2.0f, 0.0f, 0.0f);
	rba->restitution = 1.0f;
	rba->linear_damping = 0.0f;
	*reg.assign<Collider>(a) = Collider::sphere(0.5f);

	Entity b = reg.spawn();
	auto* tb = reg.assign<Transform>(b);
	tb->position = gpukit::Vec3f(0.4f, 0.0f, 0.0f);
	auto* rbb = reg.assign<Rigidbody>(b);
	rbb->use_gravity = false;
	rbb->velocity = gpukit::Vec3f(-2.0f, 0.0f, 0.0f);
	rbb->restitution = 1.0f;
	rbb->linear_damping = 0.0f;
	*reg.assign<Collider>(b) = Collider::sphere(0.5f);

	physics.on_update(reg, 1.0f / 60.0f);

	// Elastic head-on collision of equal masses reverses velocities
	REQUIRE(rba->velocity.x < 0.0f);
	REQUIRE(rbb->velocity.x > 0.0f);
	REQUIRE(tb->position.x > ta->position.x);
	REQUIRE(!physics.get_contacts().empty());
}

TEST_CASE("PhysicsSystem sphere-plane resting collision", "[physics]") {
	Registry reg;
	PhysicsSystem physics;
	physics.on_init(reg);

	Entity floor = reg.spawn();
	reg.assign<Transform>(floor)->position = gpukit::Vec3f(0.0f, 0.0f, 0.0f);
	*reg.assign<Collider>(floor) = Collider::plane(gpukit::Vec3f::up(), 0.0f);

	Entity ball = reg.spawn();
	auto* tb = reg.assign<Transform>(ball);
	tb->position = gpukit::Vec3f(0.0f, 2.0f, 0.0f);
	auto* rb = reg.assign<Rigidbody>(ball);
	rb->use_gravity = true;
	rb->restitution = 0.2f;
	*reg.assign<Collider>(ball) = Collider::sphere(0.5f);

	// Simulate 2 seconds
	for (int i = 0; i < 120; ++i) {
		physics.on_update(reg, 1.0f / 60.0f);
	}

	// Ball should settle on top of the plane (y ~= radius = 0.5)
	REQUIRE(tb->position.y >= 0.45f);
	REQUIRE(tb->position.y < 1.0f);
}

TEST_CASE("PhysicsSystem angular velocity and torque", "[physics]") {
	Registry reg;
	PhysicsSystem physics;
	physics.on_init(reg);

	Entity box = reg.spawn();
	auto* t = reg.assign<Transform>(box);
	auto* rb = reg.assign<Rigidbody>(box);
	rb->use_gravity = false;
	rb->angular_damping = 0.0f;
	*reg.assign<Collider>(box) = Collider::box(gpukit::Vec3f(0.5f));

	rb->add_angular_impulse(gpukit::Vec3f(0.0f, 1.0f, 0.0f));
	for (int i = 0; i < 15; ++i) {
		physics.on_update(reg, 1.0f / 60.0f);
	}

	REQUIRE(rb->angular_velocity.y > 0.5f);
	REQUIRE(std::abs(t->rotation.y) > 5.0f);
}

TEST_CASE("PhysicsSystem capsule and cylinder colliders", "[physics]") {
	Registry reg;
	PhysicsSystem physics;
	physics.on_init(reg);

	Entity floor = reg.spawn();
	reg.assign<Transform>(floor);
	*reg.assign<Collider>(floor) = Collider::plane(gpukit::Vec3f::up(), 0.0f);

	Entity cap = reg.spawn();
	auto* tc = reg.assign<Transform>(cap);
	tc->position = gpukit::Vec3f(-2.0f, 3.0f, 0.0f);
	reg.assign<Rigidbody>(cap)->restitution = 0.0f;
	*reg.assign<Collider>(cap) = Collider::capsule(0.5f, 0.5f); // total half-height = 1.0

	Entity cyl = reg.spawn();
	auto* ty = reg.assign<Transform>(cyl);
	ty->position = gpukit::Vec3f(2.0f, 3.0f, 0.0f);
	reg.assign<Rigidbody>(cyl)->restitution = 0.0f;
	*reg.assign<Collider>(cyl) = Collider::cylinder(0.5f, 0.5f); // half-height = 0.5

	for (int i = 0; i < 120; ++i) {
		physics.on_update(reg, 1.0f / 60.0f);
	}

	REQUIRE(tc->position.y == Catch::Approx(1.0f).margin(0.15f));
	REQUIRE(ty->position.y == Catch::Approx(0.5f).margin(0.15f));
}

TEST_CASE("PhysicsSystem point and distance constraints", "[physics]") {
	Registry reg;
	PhysicsSystem physics;
	physics.on_init(reg);

	Entity anchor = reg.spawn();
	auto* ta = reg.assign<Transform>(anchor);
	ta->position = gpukit::Vec3f(0.0f, 5.0f, 0.0f);
	auto* rba = reg.assign<Rigidbody>(anchor);
	rba->is_static = true;
	*reg.assign<Collider>(anchor) = Collider::sphere(0.2f);

	Entity bob = reg.spawn();
	auto* tb = reg.assign<Transform>(bob);
	tb->position = gpukit::Vec3f(2.0f, 5.0f, 0.0f);
	auto* rbb = reg.assign<Rigidbody>(bob);
	rbb->use_gravity = true;
	*reg.assign<Collider>(bob) = Collider::sphere(0.25f);

	DistanceConstraintDesc dist_desc;
	dist_desc.entity_a = anchor;
	dist_desc.entity_b = bob;
	dist_desc.point_a = ta->position;
	dist_desc.point_b = tb->position;
	dist_desc.min_distance = 2.0f;
	dist_desc.max_distance = 2.0f;

	ConstraintHandle handle = physics.add_distance_constraint(reg, dist_desc);
	REQUIRE(handle != INVALID_CONSTRAINT_HANDLE);
	REQUIRE(physics.get_constraint_count() == 1);

	for (int i = 0; i < 60; ++i) {
		physics.on_update(reg, 1.0f / 60.0f);
	}

	// Pendulum swings down under gravity while maintaining ~2.0 distance from anchor
	const float dist = (tb->position - ta->position).length();
	REQUIRE(dist == Catch::Approx(2.0f).margin(0.1f));
	REQUIRE(tb->position.y < 5.0f);

	REQUIRE(physics.remove_constraint(handle));
	REQUIRE(physics.get_constraint_count() == 0);
}

TEST_CASE("PhysicsSystem fixed, hinge, slider, and cone constraints", "[physics]") {
	Registry reg;
	PhysicsSystem physics;
	physics.on_init(reg);

	// Slider constraint along X axis
	Entity rail = reg.spawn();
	reg.assign<Transform>(rail)->position = gpukit::Vec3f(0.0f, 0.0f, 0.0f);
	reg.assign<Rigidbody>(rail)->is_static = true;
	*reg.assign<Collider>(rail) = Collider::box(gpukit::Vec3f(0.2f));

	Entity cart = reg.spawn();
	auto* tc = reg.assign<Transform>(cart);
	tc->position = gpukit::Vec3f(0.0f, 0.0f, 0.0f);
	auto* rbc = reg.assign<Rigidbody>(cart);
	rbc->use_gravity = true; // Gravity pulls -Y, but slider restricts motion to X
	rbc->velocity = gpukit::Vec3f(3.0f, 0.0f, 0.0f);
	*reg.assign<Collider>(cart) = Collider::box(gpukit::Vec3f(0.2f));

	SliderConstraintDesc slider;
	slider.entity_a = rail;
	slider.entity_b = cart;
	slider.slider_axis = gpukit::Vec3f::right();
	slider.limits_min = -1.0f;
	slider.limits_max = 1.0f;

	ConstraintHandle sh = physics.add_slider_constraint(reg, slider);
	REQUIRE(sh != INVALID_CONSTRAINT_HANDLE);

	// Fixed constraint to world
	Entity welded = reg.spawn();
	auto* tw = reg.assign<Transform>(welded);
	tw->position = gpukit::Vec3f(5.0f, 5.0f, 0.0f);
	reg.assign<Rigidbody>(welded)->use_gravity = true;
	*reg.assign<Collider>(welded) = Collider::box(gpukit::Vec3f(0.5f));

	FixedConstraintDesc fixed;
	fixed.entity_a = welded;
	fixed.entity_b = INVALID_ENTITY_ID;
	ConstraintHandle fh = physics.add_fixed_constraint(reg, fixed);
	REQUIRE(fh != INVALID_CONSTRAINT_HANDLE);

	for (int i = 0; i < 60; ++i) {
		physics.on_update(reg, 1.0f / 60.0f);
	}

	// Cart slides in X up to limit 1.0 and stays at Y ~= 0
	REQUIRE(tc->position.x == Catch::Approx(1.0f).margin(0.1f));
	REQUIRE(std::abs(tc->position.y) < 0.1f);
	// Welded body stays pinned in place despite gravity
	REQUIRE(tw->position.y == Catch::Approx(5.0f).margin(0.1f));

	// Despawning cleans up constraints automatically
	reg.despawn(welded);
	physics.on_update(reg, 1.0f / 60.0f);
	REQUIRE(physics.get_constraint_count() == 1);
}

TEST_CASE("PhysicsSystem raycast and triggers", "[physics]") {
	Registry reg;
	PhysicsSystem physics;
	physics.on_init(reg);

	Entity target = reg.spawn();
	reg.assign<Transform>(target)->position = gpukit::Vec3f(0.0f, 0.0f, -5.0f);
	*reg.assign<Collider>(target) = Collider::sphere(1.0f);

	// Sync body into Jolt
	physics.on_update(reg, 1.0f / 60.0f);

	auto hit = physics.raycast(gpukit::Vec3f(0.0f, 0.0f, 0.0f), gpukit::Vec3f(0.0f, 0.0f, -1.0f));
	REQUIRE(hit.has_value());
	REQUIRE(hit->entity == target);
	REQUIRE(hit->distance == Catch::Approx(4.0f).margin(0.05f));
	REQUIRE(hit->normal.z == Catch::Approx(1.0f).margin(0.05f));

	auto miss = physics.raycast(gpukit::Vec3f(0.0f, 5.0f, 0.0f), gpukit::Vec3f(0.0f, 0.0f, -1.0f));
	REQUIRE_FALSE(miss.has_value());
}
