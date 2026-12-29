#include "physics/physics_system.h"

#include "core/transform.h"
#include "gpukit/math.h"
#include "physics/collider.h"
#include "physics/rigidbody.h"

namespace glsim {

namespace {

struct WorldSphere {
	gpukit::Vec3f center;
	float radius;
};

struct WorldBox {
	gpukit::Vec3f min;
	gpukit::Vec3f max;
	gpukit::Vec3f center;
	gpukit::Vec3f half_extents;
};

WorldSphere _make_world_sphere(const Transform& t, const Collider& c) {
	const float max_scale =
			std::max({ std::abs(t.scale.x), std::abs(t.scale.y), std::abs(t.scale.z) });
	return { t.position + c.offset, c.radius * max_scale };
}

WorldBox _make_world_box(const Transform& t, const Collider& c) {
	const gpukit::Vec3f ext(std::abs(c.half_extents.x * t.scale.x),
			std::abs(c.half_extents.y * t.scale.y), std::abs(c.half_extents.z * t.scale.z));
	const gpukit::Vec3f center = t.position + c.offset;
	return { center - ext, center + ext, center, ext };
}

bool _test_sphere_sphere(
		const WorldSphere& a, const WorldSphere& b, gpukit::Vec3f& out_normal, float& out_pen) {
	const gpukit::Vec3f delta = b.center - a.center;
	const float dist_sq = delta.length_sq();
	const float radius_sum = a.radius + b.radius;
	if (dist_sq >= radius_sum * radius_sum) {
		return false;
	}

	const float dist = std::sqrt(dist_sq);
	if (dist > 1e-6f) {
		out_normal = delta / dist;
		out_pen = radius_sum - dist;
	} else {
		out_normal = gpukit::Vec3f::up();
		out_pen = radius_sum;
	}
	return true;
}

bool _test_box_box(
		const WorldBox& a, const WorldBox& b, gpukit::Vec3f& out_normal, float& out_pen) {
	const gpukit::Vec3f delta = b.center - a.center;
	const float overlap_x = (a.half_extents.x + b.half_extents.x) - std::abs(delta.x);
	if (overlap_x <= 0.0f) {
		return false;
	}
	const float overlap_y = (a.half_extents.y + b.half_extents.y) - std::abs(delta.y);
	if (overlap_y <= 0.0f) {
		return false;
	}
	const float overlap_z = (a.half_extents.z + b.half_extents.z) - std::abs(delta.z);
	if (overlap_z <= 0.0f) {
		return false;
	}

	if (overlap_x <= overlap_y && overlap_x <= overlap_z) {
		out_pen = overlap_x;
		out_normal = gpukit::Vec3f(delta.x < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f);
	} else if (overlap_y <= overlap_z) {
		out_pen = overlap_y;
		out_normal = gpukit::Vec3f(0.0f, delta.y < 0.0f ? -1.0f : 1.0f, 0.0f);
	} else {
		out_pen = overlap_z;
		out_normal = gpukit::Vec3f(0.0f, 0.0f, delta.z < 0.0f ? -1.0f : 1.0f);
	}
	return true;
}

bool _test_sphere_box(
		const WorldSphere& s, const WorldBox& b, gpukit::Vec3f& out_normal, float& out_pen) {
	const gpukit::Vec3f closest(std::clamp(s.center.x, b.min.x, b.max.x),
			std::clamp(s.center.y, b.min.y, b.max.y), std::clamp(s.center.z, b.min.z, b.max.z));

	const gpukit::Vec3f delta = closest - s.center;
	const float dist_sq = delta.length_sq();
	if (dist_sq >= s.radius * s.radius) {
		return false;
	}

	const float dist = std::sqrt(dist_sq);
	if (dist > 1e-6f) {
		out_normal = delta / dist; // From sphere to box
		out_pen = s.radius - dist;
	} else {
		// Sphere center is inside box: push out along closest face
		const float dx = b.half_extents.x - std::abs(s.center.x - b.center.x);
		const float dy = b.half_extents.y - std::abs(s.center.y - b.center.y);
		const float dz = b.half_extents.z - std::abs(s.center.z - b.center.z);
		if (dx <= dy && dx <= dz) {
			out_pen = dx + s.radius;
			out_normal = gpukit::Vec3f(s.center.x < b.center.x ? 1.0f : -1.0f, 0.0f, 0.0f);
		} else if (dy <= dz) {
			out_pen = dy + s.radius;
			out_normal = gpukit::Vec3f(0.0f, s.center.y < b.center.y ? 1.0f : -1.0f, 0.0f);
		} else {
			out_pen = dz + s.radius;
			out_normal = gpukit::Vec3f(0.0f, 0.0f, s.center.z < b.center.z ? 1.0f : -1.0f);
		}
	}
	return true;
}

bool _test_sphere_plane(const WorldSphere& s, const Transform& pt, const Collider& pc,
		gpukit::Vec3f& out_normal, float& out_pen) {
	const gpukit::Vec3f n = pc.plane_normal.normalize();
	const float d = n.dot(pt.position + pc.offset) + pc.plane_distance;
	const float dist = n.dot(s.center) - d;
	if (dist >= s.radius) {
		return false;
	}

	// Normal points from sphere (A) to plane (B), i.e., -n
	out_normal = -n;
	out_pen = s.radius - dist;
	return true;
}

bool _test_box_plane(const WorldBox& b, const Transform& pt, const Collider& pc,
		gpukit::Vec3f& out_normal, float& out_pen) {
	const gpukit::Vec3f n = pc.plane_normal.normalize();
	const float d = n.dot(pt.position + pc.offset) + pc.plane_distance;
	const float projected_radius = b.half_extents.x * std::abs(n.x) +
			b.half_extents.y * std::abs(n.y) + b.half_extents.z * std::abs(n.z);
	const float dist = n.dot(b.center) - d;
	if (dist >= projected_radius) {
		return false;
	}

	out_normal = -n;
	out_pen = projected_radius - dist;
	return true;
}

} // namespace

PhysicsSystem::PhysicsSystem() = default;

PhysicsSystem::PhysicsSystem(GpuContext& ctx) { (void)ctx; }

void PhysicsSystem::on_init(Registry& registry) { _accumulator = 0.0f; }

void PhysicsSystem::on_destroy(Registry& registry) {}

void PhysicsSystem::set_gravity(const gpukit::Vec3f& gravity) { _gravity = gravity; }

const gpukit::Vec3f& PhysicsSystem::get_gravity() const { return _gravity; }

void PhysicsSystem::set_fixed_timestep(float fixed_dt) {
	if (fixed_dt > 0.0f) {
		_fixed_dt = fixed_dt;
	}
}

float PhysicsSystem::get_fixed_timestep() const { return _fixed_dt; }

void PhysicsSystem::on_update(Registry& registry, float dt) {
	if (dt <= 0.0f) {
		return;
	}

	// Clamp max frame dt to avoid spiral of death
	constexpr float MAX_DT = 0.25f;
	_accumulator += std::min(dt, MAX_DT);

	while (_accumulator >= _fixed_dt) {
		_step(registry, _fixed_dt);
		_accumulator -= _fixed_dt;
	}
}

void PhysicsSystem::_step(Registry& registry, float ts) {
	_integration_phase(registry, ts);
	_collision_phase(registry);
}

void PhysicsSystem::_integration_phase(Registry& registry, float ts) {
	for (Entity entity : registry.view<Transform, Rigidbody>()) {
		auto [transform, rb] = registry.get_many<Transform, Rigidbody>(entity);

		const float inv_mass = rb->get_inverse_mass();
		if (inv_mass == 0.0f) {
			rb->force_acc = gpukit::Vec3f::zero();
			rb->torque_acc = gpukit::Vec3f::zero();
			continue;
		}

		gpukit::Vec3f linear_acc = rb->force_acc * inv_mass;
		if (rb->use_gravity) {
			linear_acc += _gravity;
		}

		// Semi-implicit Euler integration (linear)
		rb->velocity += linear_acc * ts;
		const float lin_damp = std::clamp(1.0f - rb->linear_damping, 0.0f, 1.0f);
		rb->velocity *= std::pow(lin_damp, ts);
		transform->position += rb->velocity * ts;

		// Angular integration (unit inertia approximation scaled by inv_mass)
		rb->angular_velocity += (rb->torque_acc * inv_mass) * ts;
		const float ang_damp = std::clamp(1.0f - rb->angular_damping, 0.0f, 1.0f);
		rb->angular_velocity *= std::pow(ang_damp, ts);
		transform->rotation += rb->angular_velocity * ts;

		// Clear accumulators
		rb->force_acc = gpukit::Vec3f::zero();
		rb->torque_acc = gpukit::Vec3f::zero();
	}
}

void PhysicsSystem::_collision_phase(Registry& registry) {
	std::vector<Entity> colliders;
	for (Entity entity : registry.view<Transform, Collider>()) {
		colliders.push_back(entity);
	}

	std::vector<Contact> contacts;

	for (size_t i = 0; i < colliders.size(); ++i) {
		const Entity entity_a = colliders[i];
		auto [ta, ca] = registry.get_many<Transform, Collider>(entity_a);

		for (size_t j = i + 1; j < colliders.size(); ++j) {
			const Entity entity_b = colliders[j];
			auto [tb, cb] = registry.get_many<Transform, Collider>(entity_b);

			if (ca->is_trigger || cb->is_trigger) {
				continue;
			}

			// Skip static-static pairs
			const Rigidbody* rba = registry.get<Rigidbody>(entity_a);
			const Rigidbody* rbb = registry.get<Rigidbody>(entity_b);
			const float inv_mass_a = rba ? rba->get_inverse_mass() : 0.0f;
			const float inv_mass_b = rbb ? rbb->get_inverse_mass() : 0.0f;
			if (inv_mass_a == 0.0f && inv_mass_b == 0.0f) {
				continue;
			}

			gpukit::Vec3f normal = gpukit::Vec3f::zero();
			float penetration = 0.0f;
			bool hit = false;

			if (ca->type == ColliderType::SPHERE && cb->type == ColliderType::SPHERE) {
				hit = _test_sphere_sphere(_make_world_sphere(*ta, *ca),
						_make_world_sphere(*tb, *cb), normal, penetration);
			} else if (ca->type == ColliderType::BOX && cb->type == ColliderType::BOX) {
				hit = _test_box_box(
						_make_world_box(*ta, *ca), _make_world_box(*tb, *cb), normal, penetration);
			} else if (ca->type == ColliderType::SPHERE && cb->type == ColliderType::BOX) {
				hit = _test_sphere_box(_make_world_sphere(*ta, *ca), _make_world_box(*tb, *cb),
						normal, penetration);
			} else if (ca->type == ColliderType::BOX && cb->type == ColliderType::SPHERE) {
				hit = _test_sphere_box(_make_world_sphere(*tb, *cb), _make_world_box(*ta, *ca),
						normal, penetration);
				normal = -normal;
			} else if (ca->type == ColliderType::SPHERE && cb->type == ColliderType::PLANE) {
				hit = _test_sphere_plane(
						_make_world_sphere(*ta, *ca), *tb, *cb, normal, penetration);
			} else if (ca->type == ColliderType::PLANE && cb->type == ColliderType::SPHERE) {
				hit = _test_sphere_plane(
						_make_world_sphere(*tb, *cb), *ta, *ca, normal, penetration);
				normal = -normal;
			} else if (ca->type == ColliderType::BOX && cb->type == ColliderType::PLANE) {
				hit = _test_box_plane(_make_world_box(*ta, *ca), *tb, *cb, normal, penetration);
			} else if (ca->type == ColliderType::PLANE && cb->type == ColliderType::BOX) {
				hit = _test_box_plane(_make_world_box(*tb, *cb), *ta, *ca, normal, penetration);
				normal = -normal;
			}

			if (hit) {
				contacts.push_back({ entity_a, entity_b, normal, penetration });
			}
		}
	}

	for (const auto& contact : contacts) {
		_resolve_contact(registry, contact);
	}
}

void PhysicsSystem::_resolve_contact(Registry& registry, const Contact& contact) {
	Transform* ta = registry.get<Transform>(contact.entity_a);
	Transform* tb = registry.get<Transform>(contact.entity_b);
	Rigidbody* rba = registry.get<Rigidbody>(contact.entity_a);
	Rigidbody* rbb = registry.get<Rigidbody>(contact.entity_b);

	const float inv_mass_a = rba ? rba->get_inverse_mass() : 0.0f;
	const float inv_mass_b = rbb ? rbb->get_inverse_mass() : 0.0f;
	const float inv_mass_sum = inv_mass_a + inv_mass_b;
	if (inv_mass_sum <= 0.0f) {
		return;
	}

	const gpukit::Vec3f vel_a = rba ? rba->velocity : gpukit::Vec3f::zero();
	const gpukit::Vec3f vel_b = rbb ? rbb->velocity : gpukit::Vec3f::zero();
	const gpukit::Vec3f rel_vel = vel_b - vel_a;

	const float vel_along_normal = rel_vel.dot(contact.normal);

	// Impulse resolution (only if objects are moving toward each other)
	if (vel_along_normal < 0.0f) {
		const float restitution =
				std::min(rba ? rba->restitution : 0.5f, rbb ? rbb->restitution : 0.5f);

		const float j = -(1.0f + restitution) * vel_along_normal / inv_mass_sum;
		const gpukit::Vec3f impulse = contact.normal * j;

		if (rba && inv_mass_a > 0.0f) {
			rba->velocity -= impulse * inv_mass_a;
		}
		if (rbb && inv_mass_b > 0.0f) {
			rbb->velocity += impulse * inv_mass_b;
		}

		// Coulomb friction impulse
		const gpukit::Vec3f new_rel_vel = (rbb ? rbb->velocity : gpukit::Vec3f::zero()) -
				(rba ? rba->velocity : gpukit::Vec3f::zero());
		gpukit::Vec3f tangent = new_rel_vel - contact.normal * new_rel_vel.dot(contact.normal);
		const float tangent_len = tangent.length();
		if (tangent_len > 1e-6f) {
			tangent /= tangent_len;
			const float jt = -new_rel_vel.dot(tangent) / inv_mass_sum;
			const float mu = std::sqrt((rba ? rba->friction : 0.4f) * (rbb ? rbb->friction : 0.4f));
			const float clamped_jt = std::clamp(jt, -j * mu, j * mu);
			const gpukit::Vec3f friction_impulse = tangent * clamped_jt;

			if (rba && inv_mass_a > 0.0f) {
				rba->velocity -= friction_impulse * inv_mass_a;
			}
			if (rbb && inv_mass_b > 0.0f) {
				rbb->velocity += friction_impulse * inv_mass_b;
			}
		}
	}

	// Positional correction to prevent sinking
	constexpr float PERCENT = 0.8f;
	constexpr float SLOP = 0.005f;
	const float correction_mag =
			std::max(contact.penetration - SLOP, 0.0f) / inv_mass_sum * PERCENT;
	const gpukit::Vec3f correction = contact.normal * correction_mag;

	if (ta && inv_mass_a > 0.0f) {
		ta->position -= correction * inv_mass_a;
	}
	if (tb && inv_mass_b > 0.0f) {
		tb->position += correction * inv_mass_b;
	}
}

} //namespace glsim
