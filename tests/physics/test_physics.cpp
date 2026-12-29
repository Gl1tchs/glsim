#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "core/registry.h"
#include "core/transform.h"
#include "physics/collider.h"
#include "physics/physics_system.h"
#include "physics/rigidbody.h"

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
	REQUIRE(rb->velocity.y == Catch::Approx(-9.81f).margin(0.2f));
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

	// Ball should settle on top of the plane (y >= radius - small tolerance)
	REQUIRE(tb->position.y >= 0.45f);
	REQUIRE(tb->position.y < 1.0f);
}
