#include "graphics/primitives.h"

#include "graphics/mesh.h"

namespace glsim {

const std::vector<MeshVertex> CUBE_VERTICES = {
	// Front face (Z = 1)
	{ { -0.5f, -0.5f, 0.5f }, 0.0f, { 0.0f, 0.0f, 1.0f }, 0.0f }, // 0
	{ { 0.5f, -0.5f, 0.5f }, 1.0f, { 0.0f, 0.0f, 1.0f }, 0.0f }, // 1
	{ { 0.5f, 0.5f, 0.5f }, 1.0f, { 0.0f, 0.0f, 1.0f }, 1.0f }, // 2
	{ { -0.5f, 0.5f, 0.5f }, 0.0f, { 0.0f, 0.0f, 1.0f }, 1.0f }, // 3

	// Back face (Z = -1)
	{ { -0.5f, -0.5f, -0.5f }, 1.0f, { 0.0f, 0.0f, -1.0f }, 0.0f }, // 4
	{ { -0.5f, 0.5f, -0.5f }, 1.0f, { 0.0f, 0.0f, -1.0f }, 1.0f }, // 5
	{ { 0.5f, 0.5f, -0.5f }, 0.0f, { 0.0f, 0.0f, -1.0f }, 1.0f }, // 6
	{ { 0.5f, -0.5f, -0.5f }, 0.0f, { 0.0f, 0.0f, -1.0f }, 0.0f }, // 7

	// Top face (Y = 1)
	{ { -0.5f, 0.5f, 0.5f }, 0.0f, { 0.0f, 1.0f, 0.0f }, 0.0f }, // 8
	{ { 0.5f, 0.5f, 0.5f }, 1.0f, { 0.0f, 1.0f, 0.0f }, 0.0f }, // 9
	{ { 0.5f, 0.5f, -0.5f }, 1.0f, { 0.0f, 1.0f, 0.0f }, 1.0f }, // 10
	{ { -0.5f, 0.5f, -0.5f }, 0.0f, { 0.0f, 1.0f, 0.0f }, 1.0f }, // 11

	// Bottom face (Y = -1)
	{ { -0.5f, -0.5f, 0.5f }, 0.0f, { 0.0f, -1.0f, 0.0f }, 1.0f }, // 12
	{ { -0.5f, -0.5f, -0.5f }, 0.0f, { 0.0f, -1.0f, 0.0f }, 0.0f }, // 13
	{ { 0.5f, -0.5f, -0.5f }, 1.0f, { 0.0f, -1.0f, 0.0f }, 0.0f }, // 14
	{ { 0.5f, -0.5f, 0.5f }, 1.0f, { 0.0f, -1.0f, 0.0f }, 1.0f }, // 15

	// Right face (X = 1)
	{ { 0.5f, -0.5f, 0.5f }, 0.0f, { 1.0f, 0.0f, 0.0f }, 0.0f }, // 16
	{ { 0.5f, -0.5f, -0.5f }, 1.0f, { 1.0f, 0.0f, 0.0f }, 0.0f }, // 17
	{ { 0.5f, 0.5f, -0.5f }, 1.0f, { 1.0f, 0.0f, 0.0f }, 1.0f }, // 18
	{ { 0.5f, 0.5f, 0.5f }, 0.0f, { 1.0f, 0.0f, 0.0f }, 1.0f }, // 19

	// Left face (X = -1)
	{ { -0.5f, -0.5f, 0.5f }, 1.0f, { -1.0f, 0.0f, 0.0f }, 0.0f }, // 20
	{ { -0.5f, 0.5f, 0.5f }, 1.0f, { -1.0f, 0.0f, 0.0f }, 1.0f }, // 21
	{ { -0.5f, 0.5f, -0.5f }, 0.0f, { -1.0f, 0.0f, 0.0f }, 1.0f }, // 22
	{ { -0.5f, -0.5f, -0.5f }, 0.0f, { -1.0f, 0.0f, 0.0f }, 0.0f } // 23
};

const std::vector<uint32_t> CUBE_INDICES = {
	0, 1, 2, 0, 2, 3, // Front
	4, 5, 6, 4, 6, 7, // Back
	8, 9, 10, 8, 10, 11, // Top
	12, 13, 14, 12, 14, 15, // Bottom
	16, 17, 18, 16, 18, 19, // Right
	20, 21, 22, 20, 22, 23 // Left
};

std::shared_ptr<StaticMesh> create_cube_mesh() {
	return StaticMesh::create(CUBE_VERTICES, CUBE_INDICES);
}

const std::vector<MeshVertex> PLANE_VERTICES = {
	{ { -0.5f, 0.0f, 0.5f }, 0.0f, { 0.0f, 1.0f, 0.0f }, 0.0f },
	{ { 0.5f, 0.0f, 0.5f }, 1.0f, { 0.0f, 1.0f, 0.0f }, 0.0f },
	{ { 0.5f, 0.0f, -0.5f }, 1.0f, { 0.0f, 1.0f, 0.0f }, 1.0f },
	{ { -0.5f, 0.0f, -0.5f }, 0.0f, { 0.0f, 1.0f, 0.0f }, 1.0f },
};

const std::vector<uint32_t> PLANE_INDICES = { 0, 1, 2, 0, 2, 3 };

std::shared_ptr<StaticMesh> create_plane_mesh() {
	return StaticMesh::create(PLANE_VERTICES, PLANE_INDICES);
}

std::shared_ptr<StaticMesh> create_sphere_mesh(uint32_t sectors, uint32_t stacks) {
	std::vector<MeshVertex> vertices;
	std::vector<uint32_t> indices;

	gpukit::Vec3f v_pos;
	gpukit::Vec3f v_normal;
	float s, t;

	const float pi = std::numbers::pi_v<float>;
	float sector_step = 2.0f * pi / sectors;
	float stack_step = pi / stacks;
	float sector_angle, stack_angle;

	for (unsigned int i = 0; i <= stacks; ++i) {
		stack_angle = pi / 2.0f - i * stack_step; // starting from pi/2 to -pi/2
		float xy = cosf(stack_angle); // r * cos(u)
		v_pos.z = sinf(stack_angle); // r * sin(u)

		for (unsigned int j = 0; j <= sectors; ++j) {
			sector_angle = j * sector_step; // starting from 0 to 2pi

			// Position
			v_pos.x = xy * cosf(sector_angle); // r * cos(u) * cos(v)
			v_pos.y = xy * sinf(sector_angle); // r * cos(u) * sin(v)

			// Normal vector (for a unit sphere, this is just the position)
			v_normal = v_pos;

			// TexCoords
			s = (float)j / sectors;
			t = (float)i / stacks;

			vertices.push_back({ v_pos, s, v_normal, t });
		}
	}

	// Generate Indices
	uint32_t k1, k2;
	for (unsigned int i = 0; i < stacks; ++i) {
		k1 = i * (sectors + 1); // beginning of current stack
		k2 = k1 + sectors + 1; // beginning of next stack

		for (unsigned int j = 0; j < sectors; ++j, ++k1, ++k2) {
			if (i != 0) {
				indices.push_back(k1);
				indices.push_back(k2);
				indices.push_back(k1 + 1);
			}

			if (i != (stacks - 1)) {
				indices.push_back(k1 + 1);
				indices.push_back(k2);
				indices.push_back(k2 + 1);
			}
		}
	}

	return StaticMesh::create(vertices, indices);
}

std::shared_ptr<StaticMesh> create_arrow_mesh(uint32_t segments) {
	// Arrow oriented along +Y from y = 0.0 to y = 1.0 (shaft 0..0.7, cone head 0.7..1.0)
	std::vector<MeshVertex> vertices;
	std::vector<uint32_t> indices;

	const float shaft_r = 0.07f;
	const float head_r = 0.19f;
	const float shaft_h = 0.70f;
	const float total_h = 1.00f;
	const float two_pi = 2.0f * static_cast<float>(M_PI);

	auto push_ring = [&](float y, float r, float ny, float nr) {
		const uint32_t start = static_cast<uint32_t>(vertices.size());

		for (uint32_t i = 0; i <= segments; ++i) {
			const float u = static_cast<float>(i) / static_cast<float>(segments);
			const float angle = u * two_pi;
			const float ca = std::cos(angle);
			const float sa = std::sin(angle);

			gpukit::Vec3f pos(ca * r, y, sa * r);
			gpukit::Vec3f nrm = gpukit::Vec3f(ca * nr, ny, sa * nr).normalize();
			vertices.push_back({ pos, u, nrm, y });
		}

		return start;
	};

	auto stitch_rings = [&](uint32_t a, uint32_t b) {
		for (uint32_t i = 0; i < segments; ++i) {
			indices.push_back(a + i);
			indices.push_back(b + i);
			indices.push_back(a + i + 1);
			indices.push_back(a + i + 1);
			indices.push_back(b + i);
			indices.push_back(b + i + 1);
		}
	};

	// Shaft cylinder
	const uint32_t shaft_bot = push_ring(0.0f, shaft_r, 0.0f, 1.0f);
	const uint32_t shaft_top = push_ring(shaft_h, shaft_r, 0.0f, 1.0f);
	stitch_rings(shaft_bot, shaft_top);

	// Cone head
	const float cone_h = total_h - shaft_h;
	const float slope_len = std::sqrt(head_r * head_r + cone_h * cone_h);
	const uint32_t head_base = push_ring(shaft_h, head_r, head_r / slope_len, cone_h / slope_len);
	const uint32_t head_tip = push_ring(total_h, 0.0f, head_r / slope_len, cone_h / slope_len);
	stitch_rings(head_base, head_tip);

	// Base cap of cone head
	const uint32_t cap_center = static_cast<uint32_t>(vertices.size());
	vertices.push_back(
			{ gpukit::Vec3f(0.0f, shaft_h, 0.0f), 0.5f, gpukit::Vec3f(0.0f, -1.0f, 0.0f), 0.5f });

	const uint32_t cap_ring = push_ring(shaft_h, head_r, -1.0f, 0.0f);

	for (uint32_t i = 0; i < segments; ++i) {
		indices.push_back(cap_center);
		indices.push_back(cap_ring + i + 1);
		indices.push_back(cap_ring + i);
	}

	return StaticMesh::create(vertices, indices);
}

} //namespace glsim
