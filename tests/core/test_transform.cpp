#include <catch2/catch_test_macros.hpp>

#include "core/transform.h"

using namespace glsim;

TEST_CASE("Transform initialization", "[core]") {
	Transform t;

	REQUIRE(t.position == gpukit::Vec3f::zero());
	REQUIRE(t.scale == gpukit::Vec3f::one());
	REQUIRE(t.rotation == gpukit::Vec3f::zero());
}

TEST_CASE("Translate transform", "[core]") {
	Transform t;
	gpukit::Vec3f translation(1.0f, 2.0f, 3.0f);
	t.translate(translation);

	REQUIRE(t.position == translation);
}

TEST_CASE("Rotate transform", "[core]") {
	Transform t;
	t.rotate(90.0f, gpukit::Vec3f::up());

	REQUIRE(t.rotation == gpukit::Vec3f{ 0.0f, 90.0f, 0.0f });
}

TEST_CASE("Transform directions", "[core]") {
	Transform t;

	REQUIRE(t.get_forward() == gpukit::Vec3f::forward());
	REQUIRE(t.get_right() == gpukit::Vec3f::right());
	REQUIRE(t.get_up() == gpukit::Vec3f::up());
}

TEST_CASE("Transform matrix", "[core]") {
	Transform t;
	gpukit::Mat4 matrix = t.to_mat4();

	REQUIRE(matrix == gpukit::Mat4(1.0f));
}
