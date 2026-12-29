#include "physics/physics_system.h"

#include "core/log.h"
#include "core/transform.h"
#include "gpukit/math.h"
#include "physics/collider.h"
#include "physics/rigidbody.h"

#ifdef GL_USE_JOLT_PHYSICS

#include <Jolt/Jolt.h>

#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Body/BodyLockMulti.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/ContactListener.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/CylinderShape.h>
#include <Jolt/Physics/Collision/Shape/EmptyShape.h>
#include <Jolt/Physics/Collision/Shape/PlaneShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Constraints/ConeConstraint.h>
#include <Jolt/Physics/Constraints/DistanceConstraint.h>
#include <Jolt/Physics/Constraints/FixedConstraint.h>
#include <Jolt/Physics/Constraints/HingeConstraint.h>
#include <Jolt/Physics/Constraints/PointConstraint.h>
#include <Jolt/Physics/Constraints/SliderConstraint.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/RegisterTypes.h>

#include <algorithm>
#include <cmath>
#include <mutex>
#include <numbers>
#include <thread>
#include <unordered_map>
#include <unordered_set>

namespace glsim {

namespace {

namespace Layers {
static constexpr JPH::ObjectLayer NON_MOVING = 0;
static constexpr JPH::ObjectLayer MOVING = 1;
static constexpr JPH::ObjectLayer NUM_LAYERS = 2;
} // namespace Layers

namespace BroadPhaseLayers {
static constexpr JPH::BroadPhaseLayer NON_MOVING(0);
static constexpr JPH::BroadPhaseLayer MOVING(1);
static constexpr JPH::uint NUM_LAYERS(2);
} // namespace BroadPhaseLayers

class ObjectLayerPairFilterImpl final : public JPH::ObjectLayerPairFilter {
public:
	bool ShouldCollide(JPH::ObjectLayer inObject1, JPH::ObjectLayer inObject2) const override {
		switch (inObject1) {
			case Layers::NON_MOVING:
				return inObject2 == Layers::MOVING;
			case Layers::MOVING:
				return true;
			default:
				return false;
		}
	}
};

class BPLayerInterfaceImpl final : public JPH::BroadPhaseLayerInterface {
public:
	BPLayerInterfaceImpl() {
		_object_to_broad_phase[Layers::NON_MOVING] = BroadPhaseLayers::NON_MOVING;
		_object_to_broad_phase[Layers::MOVING] = BroadPhaseLayers::MOVING;
	}

	JPH::uint GetNumBroadPhaseLayers() const override { return BroadPhaseLayers::NUM_LAYERS; }

	JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer inLayer) const override {
		return _object_to_broad_phase[inLayer];
	}

#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
	const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer inLayer) const override {
		switch ((JPH::BroadPhaseLayer::Type)inLayer) {
			case (JPH::BroadPhaseLayer::Type)BroadPhaseLayers::NON_MOVING:
				return "NON_MOVING";
			case (JPH::BroadPhaseLayer::Type)BroadPhaseLayers::MOVING:
				return "MOVING";
			default:
				return "INVALID";
		}
	}
#endif

private:
	JPH::BroadPhaseLayer _object_to_broad_phase[Layers::NUM_LAYERS];
};

class ObjectVsBroadPhaseLayerFilterImpl final : public JPH::ObjectVsBroadPhaseLayerFilter {
public:
	bool ShouldCollide(JPH::ObjectLayer inLayer1, JPH::BroadPhaseLayer inLayer2) const override {
		switch (inLayer1) {
			case Layers::NON_MOVING:
				return inLayer2 == BroadPhaseLayers::MOVING;
			case Layers::MOVING:
				return true;
			default:
				return false;
		}
	}
};

class ContactCollector final : public JPH::ContactListener {
public:
	void clear() {
		std::lock_guard<std::mutex> lock(_mutex);
		_pending.clear();
	}

	void drain(std::vector<ContactEvent>& out) {
		std::lock_guard<std::mutex> lock(_mutex);
		out.insert(out.end(), _pending.begin(), _pending.end());
		_pending.clear();
	}

	void OnContactAdded(const JPH::Body& inBody1, const JPH::Body& inBody2,
			const JPH::ContactManifold& inManifold, JPH::ContactSettings& /*ioSettings*/) override {
		_record(inBody1, inBody2, inManifold);
	}

	void OnContactPersisted(const JPH::Body& inBody1, const JPH::Body& inBody2,
			const JPH::ContactManifold& inManifold, JPH::ContactSettings& /*ioSettings*/) override {
		_record(inBody1, inBody2, inManifold);
	}

private:
	void _record(const JPH::Body& b1, const JPH::Body& b2, const JPH::ContactManifold& manifold) {
		ContactEvent ev;
		ev.entity_a = static_cast<Entity>(b1.GetUserData());
		ev.entity_b = static_cast<Entity>(b2.GetUserData());
		if (manifold.mRelativeContactPointsOn1.size() > 0) {
			const JPH::RVec3 p = manifold.GetWorldSpaceContactPointOn1(0);
			ev.point = gpukit::Vec3f(static_cast<float>(p.GetX()), static_cast<float>(p.GetY()),
					static_cast<float>(p.GetZ()));
		}
		ev.normal = gpukit::Vec3f(manifold.mWorldSpaceNormal.GetX(),
				manifold.mWorldSpaceNormal.GetY(), manifold.mWorldSpaceNormal.GetZ());
		ev.penetration = manifold.mPenetrationDepth;
		ev.is_trigger = b1.IsSensor() || b2.IsSensor();

		std::lock_guard<std::mutex> lock(_mutex);
		_pending.push_back(ev);
	}

	std::mutex _mutex;
	std::vector<ContactEvent> _pending;
};

void ensure_jolt_initialized() {
	static std::once_flag init_flag;
	std::call_once(init_flag, []() {
		JPH::RegisterDefaultAllocator();
		JPH::Factory::sInstance = new JPH::Factory();
		JPH::RegisterTypes();
	});
}

inline JPH::Vec3 to_jph(const gpukit::Vec3f& v) { return JPH::Vec3(v.x, v.y, v.z); }

inline gpukit::Vec3f from_jph(const JPH::Vec3& v) {
	return gpukit::Vec3f(v.GetX(), v.GetY(), v.GetZ());
}

inline bool vec3_nearly_equal(const gpukit::Vec3f& a, const gpukit::Vec3f& b, float eps = 1e-5f) {
	return std::abs(a.x - b.x) <= eps && std::abs(a.y - b.y) <= eps && std::abs(a.z - b.z) <= eps;
}

// Convert Transform::rotation (Euler degrees, R_y * R_x * R_z) to JPH::Quat
JPH::Quat euler_deg_to_quat(const gpukit::Vec3f& euler_deg) {
	const float pitch = gpukit::math::as_radians(euler_deg.x);
	const float yaw = gpukit::math::as_radians(euler_deg.y);
	const float roll = gpukit::math::as_radians(euler_deg.z);

	const JPH::Quat qx = JPH::Quat::sRotation(JPH::Vec3::sAxisX(), pitch);
	const JPH::Quat qy = JPH::Quat::sRotation(JPH::Vec3::sAxisY(), yaw);
	const JPH::Quat qz = JPH::Quat::sRotation(JPH::Vec3::sAxisZ(), roll);
	return (qy * qx * qz).Normalized();
}

// Convert JPH::Quat back to Euler degrees matching R_y * R_x * R_z
gpukit::Vec3f quat_to_euler_deg(const JPH::Quat& q) {
	const JPH::Mat44 m = JPH::Mat44::sRotation(q);
	const float sin_x = std::clamp(-m(1, 2), -1.0f, 1.0f);
	const float pitch = std::asin(sin_x);
	float yaw = 0.0f;
	float roll = 0.0f;

	if (std::abs(std::cos(pitch)) > 1e-6f) {
		yaw = std::atan2(m(0, 2), m(2, 2));
		roll = std::atan2(m(1, 0), m(1, 1));
	} else {
		yaw = std::atan2(-m(2, 0), m(0, 0));
		roll = 0.0f;
	}

	constexpr float RAD_TO_DEG = 180.0f / std::numbers::pi_v<float>;
	return gpukit::Vec3f(pitch * RAD_TO_DEG, yaw * RAD_TO_DEG, roll * RAD_TO_DEG);
}

JPH::Vec3 make_perpendicular(const JPH::Vec3& axis) {
	const JPH::Vec3 n = axis.NormalizedOr(JPH::Vec3::sAxisY());
	const JPH::Vec3 ref =
			std::abs(n.GetY()) < 0.9f ? JPH::Vec3::sAxisY() : JPH::Vec3::sAxisX();
	return n.Cross(ref).Normalized();
}

JPH::EMotionType to_jph_motion_type(MotionType type) {
	switch (type) {
		case MotionType::DYNAMIC:
			return JPH::EMotionType::Dynamic;
		case MotionType::KINEMATIC:
			return JPH::EMotionType::Kinematic;
		case MotionType::STATIC:
		default:
			return JPH::EMotionType::Static;
	}
}

JPH::EAllowedDOFs compute_allowed_dofs(const Rigidbody* rb) {
	if (!rb) {
		return JPH::EAllowedDOFs::All;
	}
	JPH::EAllowedDOFs dofs = JPH::EAllowedDOFs::None;
	if (!rb->lock_position_x) {
		dofs |= JPH::EAllowedDOFs::TranslationX;
	}
	if (!rb->lock_position_y) {
		dofs |= JPH::EAllowedDOFs::TranslationY;
	}
	if (!rb->lock_position_z) {
		dofs |= JPH::EAllowedDOFs::TranslationZ;
	}
	if (!rb->lock_rotation_x) {
		dofs |= JPH::EAllowedDOFs::RotationX;
	}
	if (!rb->lock_rotation_y) {
		dofs |= JPH::EAllowedDOFs::RotationY;
	}
	if (!rb->lock_rotation_z) {
		dofs |= JPH::EAllowedDOFs::RotationZ;
	}
	return dofs == JPH::EAllowedDOFs::None ? JPH::EAllowedDOFs::All : dofs;
}

struct ShapeKey {
	bool has_collider = false;
	ColliderType type = ColliderType::SPHERE;
	gpukit::Vec3f offset = gpukit::Vec3f::zero();
	float radius = 0.5f;
	float half_height = 0.5f;
	gpukit::Vec3f half_extents = gpukit::Vec3f(0.5f);
	gpukit::Vec3f plane_normal = gpukit::Vec3f::up();
	float plane_distance = 0.0f;
	gpukit::Vec3f scale = gpukit::Vec3f::one();

	bool operator==(const ShapeKey& o) const {
		return has_collider == o.has_collider && type == o.type &&
				vec3_nearly_equal(offset, o.offset) && std::abs(radius - o.radius) <= 1e-5f &&
				std::abs(half_height - o.half_height) <= 1e-5f &&
				vec3_nearly_equal(half_extents, o.half_extents) &&
				vec3_nearly_equal(plane_normal, o.plane_normal) &&
				std::abs(plane_distance - o.plane_distance) <= 1e-5f &&
				vec3_nearly_equal(scale, o.scale);
	}
	bool operator!=(const ShapeKey& o) const { return !(*this == o); }
};

ShapeKey make_shape_key(const Transform& t, const Collider* c) {
	ShapeKey key;
	key.scale = t.scale;
	if (!c) {
		key.has_collider = false;
		return key;
	}
	key.has_collider = true;
	key.type = c->type;
	key.offset = c->offset;
	key.radius = c->radius;
	key.half_height = c->half_height;
	key.half_extents = c->half_extents;
	key.plane_normal = c->plane_normal;
	key.plane_distance = c->plane_distance;
	return key;
}

JPH::ShapeRefC build_jolt_shape(const Transform& t, const Collider* c) {
	constexpr float MIN_DIM = 1e-3f;
	JPH::ShapeRefC base_shape;

	if (!c) {
		JPH::EmptyShapeSettings empty_settings;
		auto res = empty_settings.Create();
		return res.Get();
	}

	const float sx = std::max(std::abs(t.scale.x), MIN_DIM);
	const float sy = std::max(std::abs(t.scale.y), MIN_DIM);
	const float sz = std::max(std::abs(t.scale.z), MIN_DIM);

	switch (c->type) {
		case ColliderType::SPHERE: {
			const float max_s = std::max({ sx, sy, sz });
			const float r = std::max(c->radius * max_s, MIN_DIM);
			JPH::SphereShapeSettings settings(r);
			base_shape = settings.Create().Get();
			break;
		}
		case ColliderType::BOX: {
			const JPH::Vec3 he(std::max(c->half_extents.x * sx, MIN_DIM),
					std::max(c->half_extents.y * sy, MIN_DIM),
					std::max(c->half_extents.z * sz, MIN_DIM));
			const float convex_radius =
					std::min({ JPH::cDefaultConvexRadius, he.GetX() * 0.1f, he.GetY() * 0.1f,
							he.GetZ() * 0.1f });
			JPH::BoxShapeSettings settings(he, convex_radius);
			base_shape = settings.Create().Get();
			break;
		}
		case ColliderType::PLANE: {
			const JPH::Vec3 n = to_jph(c->plane_normal).NormalizedOr(JPH::Vec3::sAxisY());
			const JPH::Plane plane = JPH::Plane::sFromPointAndNormal(n * c->plane_distance, n);
			JPH::PlaneShapeSettings settings(plane);
			base_shape = settings.Create().Get();
			break;
		}
		case ColliderType::CAPSULE: {
			const float r = std::max(c->radius * std::max(sx, sz), MIN_DIM);
			const float hh = std::max(c->half_height * sy, MIN_DIM);
			JPH::CapsuleShapeSettings settings(hh, r);
			base_shape = settings.Create().Get();
			break;
		}
		case ColliderType::CYLINDER: {
			const float r = std::max(c->radius * std::max(sx, sz), MIN_DIM);
			const float hh = std::max(c->half_height * sy, MIN_DIM);
			const float convex_radius = std::min({ JPH::cDefaultConvexRadius, r * 0.1f, hh * 0.1f });
			JPH::CylinderShapeSettings settings(hh, r, convex_radius);
			base_shape = settings.Create().Get();
			break;
		}
	}

	if (c->offset.length_sq() > 1e-10f) {
		JPH::RotatedTranslatedShapeSettings rt_settings(
				to_jph(c->offset), JPH::Quat::sIdentity(), base_shape);
		return rt_settings.Create().Get();
	}
	return base_shape;
}

} // namespace

struct PhysicsSystem::Impl {
	struct BodyRecord {
		JPH::BodyID body_id;
		ShapeKey shape_key;
		MotionType motion_type = MotionType::STATIC;
		bool is_trigger = false;
		bool use_ccd = false;
		JPH::EAllowedDOFs allowed_dofs = JPH::EAllowedDOFs::All;
		float mass = 1.0f;
		float linear_damping = 0.01f;
		float angular_damping = 0.05f;
		float restitution = 0.5f;
		float friction = 0.4f;
		float gravity_factor = 1.0f;

		gpukit::Vec3f last_position = gpukit::Vec3f::zero();
		gpukit::Vec3f last_rotation = gpukit::Vec3f::zero();
		gpukit::Vec3f last_velocity = gpukit::Vec3f::zero();
		gpukit::Vec3f last_angular_velocity = gpukit::Vec3f::zero();
	};

	struct ConstraintRecord {
		JPH::Ref<JPH::Constraint> constraint;
		Entity entity_a = INVALID_ENTITY_ID;
		Entity entity_b = INVALID_ENTITY_ID;
	};

	std::unique_ptr<JPH::TempAllocatorImpl> temp_allocator;
	std::unique_ptr<JPH::JobSystemThreadPool> job_system;
	BPLayerInterfaceImpl broad_phase_layer_interface;
	ObjectVsBroadPhaseLayerFilterImpl object_vs_broadphase_layer_filter;
	ObjectLayerPairFilterImpl object_vs_object_layer_filter;
	ContactCollector contact_collector;
	std::unique_ptr<JPH::PhysicsSystem> jolt_system;

	std::unordered_map<Entity, BodyRecord> bodies;
	std::unordered_map<ConstraintHandle, ConstraintRecord> constraints;
	ConstraintHandle next_constraint_handle = 1;
	bool initialized = false;

	void init(const gpukit::Vec3f& gravity) {
		shutdown();
		ensure_jolt_initialized();

		constexpr JPH::uint MAX_BODIES = 16384;
		constexpr JPH::uint NUM_BODY_MUTEXES = 0;
		constexpr JPH::uint MAX_BODY_PAIRS = 16384;
		constexpr JPH::uint MAX_CONTACT_CONSTRAINTS = 16384;

		temp_allocator = std::make_unique<JPH::TempAllocatorImpl>(10 * 1024 * 1024);
		const unsigned int hw_threads = std::max(1u, std::thread::hardware_concurrency());
		const int worker_threads = std::max(1, static_cast<int>(hw_threads) - 1);
		job_system = std::make_unique<JPH::JobSystemThreadPool>(
				JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, worker_threads);

		jolt_system = std::make_unique<JPH::PhysicsSystem>();
		jolt_system->Init(MAX_BODIES, NUM_BODY_MUTEXES, MAX_BODY_PAIRS, MAX_CONTACT_CONSTRAINTS,
				broad_phase_layer_interface, object_vs_broadphase_layer_filter,
				object_vs_object_layer_filter);
		jolt_system->SetContactListener(&contact_collector);
		jolt_system->SetGravity(to_jph(gravity));
		initialized = true;
	}

	void shutdown() {
		if (!initialized) {
			return;
		}
		clear_constraints();
		if (jolt_system) {
			auto& bi = jolt_system->GetBodyInterface();
			for (auto& [entity, rec] : bodies) {
				if (!rec.body_id.IsInvalid()) {
					bi.RemoveBody(rec.body_id);
					bi.DestroyBody(rec.body_id);
				}
			}
			bodies.clear();
			jolt_system->SetContactListener(nullptr);
			jolt_system.reset();
		}
		contact_collector.clear();
		job_system.reset();
		temp_allocator.reset();
		initialized = false;
	}

	void remove_constraints_for_entity(Entity entity) {
		if (!jolt_system) {
			return;
		}
		for (auto it = constraints.begin(); it != constraints.end();) {
			if (it->second.entity_a == entity || it->second.entity_b == entity) {
				jolt_system->RemoveConstraint(it->second.constraint.GetPtr());
				it = constraints.erase(it);
			} else {
				++it;
			}
		}
	}

	void clear_constraints() {
		if (jolt_system) {
			for (auto& [handle, rec] : constraints) {
				jolt_system->RemoveConstraint(rec.constraint.GetPtr());
			}
		}
		constraints.clear();
	}

	MotionType resolve_motion_type(const Rigidbody* rb, const Collider* c) const {
		if (c && c->type == ColliderType::PLANE) {
			return MotionType::STATIC;
		}
		if (!rb) {
			return MotionType::STATIC;
		}
		return rb->get_effective_motion_type();
	}

	BodyRecord* create_body(
			Entity entity, const Transform& t, const Rigidbody* rb, const Collider* c) {
		const MotionType motion = resolve_motion_type(rb, c);
		const JPH::EMotionType jph_motion = to_jph_motion_type(motion);
		const JPH::ObjectLayer layer =
				(motion == MotionType::STATIC) ? Layers::NON_MOVING : Layers::MOVING;

		JPH::ShapeRefC shape = build_jolt_shape(t, c);
		JPH::BodyCreationSettings bcs(shape, to_jph(t.position), euler_deg_to_quat(t.rotation),
				jph_motion, layer);
		bcs.mUserData = static_cast<JPH::uint64>(entity);
		bcs.mIsSensor = c ? c->is_trigger : false;
		bcs.mAllowDynamicOrKinematic = !(c && c->type == ColliderType::PLANE);

		if (rb) {
			bcs.mLinearDamping = std::max(0.0f, rb->linear_damping);
			bcs.mAngularDamping = std::max(0.0f, rb->angular_damping);
			bcs.mRestitution = std::clamp(rb->restitution, 0.0f, 1.0f);
			bcs.mFriction = std::max(0.0f, rb->friction);
			bcs.mGravityFactor = rb->use_gravity ? rb->gravity_factor : 0.0f;
			bcs.mAllowSleeping = rb->allow_sleeping;
			bcs.mMotionQuality = rb->use_ccd ? JPH::EMotionQuality::LinearCast
											 : JPH::EMotionQuality::Discrete;
			bcs.mAllowedDOFs = compute_allowed_dofs(rb);

			if (motion == MotionType::DYNAMIC) {
				const float m = std::max(rb->mass, 1e-4f);
				if (!c) {
					// EmptyShape has no analytic inertia; provide unit-sphere inertia
					bcs.mOverrideMassProperties =
							JPH::EOverrideMassProperties::MassAndInertiaProvided;
					bcs.mMassPropertiesOverride.mMass = m;
					bcs.mMassPropertiesOverride.mInertia = JPH::Mat44::sScale(0.4f * m);
				} else {
					bcs.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
					bcs.mMassPropertiesOverride.mMass = m;
				}
			}
		} else {
			bcs.mRestitution = 0.5f;
			bcs.mFriction = 0.4f;
		}

		auto& bi = jolt_system->GetBodyInterface();
		const JPH::EActivation activation = (motion == MotionType::STATIC)
				? JPH::EActivation::DontActivate
				: JPH::EActivation::Activate;
		const JPH::BodyID body_id = bi.CreateAndAddBody(bcs, activation);
		if (body_id.IsInvalid()) {
			GL_LOG_ERROR("Failed to create Jolt physics body for entity {}", entity);
			return nullptr;
		}

		if (rb && motion != MotionType::STATIC) {
			bi.SetLinearAndAngularVelocity(
					body_id, to_jph(rb->velocity), to_jph(rb->angular_velocity));
		}

		BodyRecord rec;
		rec.body_id = body_id;
		rec.shape_key = make_shape_key(t, c);
		rec.motion_type = motion;
		rec.is_trigger = bcs.mIsSensor;
		rec.use_ccd = rb ? rb->use_ccd : false;
		rec.allowed_dofs = bcs.mAllowedDOFs;
		rec.mass = rb ? rb->mass : 0.0f;
		rec.linear_damping = bcs.mLinearDamping;
		rec.angular_damping = bcs.mAngularDamping;
		rec.restitution = bcs.mRestitution;
		rec.friction = bcs.mFriction;
		rec.gravity_factor = bcs.mGravityFactor;
		rec.last_position = t.position;
		rec.last_rotation = t.rotation;
		rec.last_velocity = rb ? rb->velocity : gpukit::Vec3f::zero();
		rec.last_angular_velocity = rb ? rb->angular_velocity : gpukit::Vec3f::zero();

		auto [it, _] = bodies.emplace(entity, rec);
		return &it->second;
	}

	JPH::BodyID ensure_body(Registry& registry, Entity entity) {
		if (!is_entity_valid(entity) || !registry.is_valid(entity)) {
			return JPH::BodyID();
		}
		auto it = bodies.find(entity);
		if (it != bodies.end()) {
			return it->second.body_id;
		}
		const Transform* t = registry.get<Transform>(entity);
		const Rigidbody* rb = registry.get<Rigidbody>(entity);
		const Collider* c = registry.get<Collider>(entity);
		if (!t || (!rb && !c)) {
			return JPH::BodyID();
		}
		BodyRecord* rec = create_body(entity, *t, rb, c);
		return rec ? rec->body_id : JPH::BodyID();
	}

	void sync_from_registry(Registry& registry) {
		auto& bi = jolt_system->GetBodyInterface();
		std::unordered_set<Entity> active_entities;

		// Collect all entities that have Transform + (Collider or Rigidbody)
		for (Entity e : registry.view<Transform, Collider>()) {
			active_entities.insert(e);
		}
		for (Entity e : registry.view<Transform, Rigidbody>()) {
			active_entities.insert(e);
		}

		// Destroy bodies for despawned or stripped entities
		for (auto it = bodies.begin(); it != bodies.end();) {
			const Entity e = it->first;
			if (!registry.is_valid(e) || active_entities.find(e) == active_entities.end()) {
				remove_constraints_for_entity(e);
				bi.RemoveBody(it->second.body_id);
				bi.DestroyBody(it->second.body_id);
				it = bodies.erase(it);
			} else {
				++it;
			}
		}

		// Create or update active bodies
		for (Entity e : active_entities) {
			Transform* t = registry.get<Transform>(e);
			Rigidbody* rb = registry.get<Rigidbody>(e);
			Collider* c = registry.get<Collider>(e);

			auto it = bodies.find(e);
			if (it == bodies.end()) {
				BodyRecord* rec = create_body(e, *t, rb, c);
				if (!rec) {
					continue;
				}
				it = bodies.find(e);
			} else {
				BodyRecord& rec = it->second;
				const ShapeKey new_shape_key = make_shape_key(*t, c);
				const MotionType new_motion = resolve_motion_type(rb, c);
				const bool new_trigger = c ? c->is_trigger : false;
				const JPH::EAllowedDOFs new_dofs = compute_allowed_dofs(rb);
				const bool new_ccd = rb ? rb->use_ccd : false;
				const float new_mass = rb ? rb->mass : 0.0f;

				// Rebuild body if structural properties changed
				if (new_shape_key != rec.shape_key || new_motion != rec.motion_type ||
						new_dofs != rec.allowed_dofs ||
						(new_motion == MotionType::DYNAMIC &&
								std::abs(new_mass - rec.mass) > 1e-5f)) {
					const JPH::BodyID old_id = rec.body_id;
					bi.RemoveBody(old_id);
					bi.DestroyBody(old_id);
					bodies.erase(it);
					BodyRecord* rebuilt = create_body(e, *t, rb, c);
					if (!rebuilt) {
						continue;
					}
					it = bodies.find(e);
				} else {
					if (new_trigger != rec.is_trigger) {
						JPH::BodyLockWrite lock(jolt_system->GetBodyLockInterface(), rec.body_id);
						if (lock.Succeeded()) {
							lock.GetBody().SetIsSensor(new_trigger);
						}
						rec.is_trigger = new_trigger;
					}
					if (new_ccd != rec.use_ccd) {
						bi.SetMotionQuality(rec.body_id,
								new_ccd ? JPH::EMotionQuality::LinearCast
										: JPH::EMotionQuality::Discrete);
						rec.use_ccd = new_ccd;
					}
					if (rb) {
						const float gf = rb->use_gravity ? rb->gravity_factor : 0.0f;
						if (std::abs(gf - rec.gravity_factor) > 1e-5f) {
							bi.SetGravityFactor(rec.body_id, gf);
							rec.gravity_factor = gf;
						}
						const float rest = std::clamp(rb->restitution, 0.0f, 1.0f);
						if (std::abs(rest - rec.restitution) > 1e-5f) {
							bi.SetRestitution(rec.body_id, rest);
							rec.restitution = rest;
						}
						const float fric = std::max(0.0f, rb->friction);
						if (std::abs(fric - rec.friction) > 1e-5f) {
							bi.SetFriction(rec.body_id, fric);
							rec.friction = fric;
						}
						if (std::abs(rb->linear_damping - rec.linear_damping) > 1e-5f ||
								std::abs(rb->angular_damping - rec.angular_damping) > 1e-5f) {
							JPH::BodyLockWrite lock(
									jolt_system->GetBodyLockInterface(), rec.body_id);
							if (lock.Succeeded() && lock.GetBody().GetMotionPropertiesUnchecked()) {
								auto* mp = lock.GetBody().GetMotionProperties();
								mp->SetLinearDamping(std::max(0.0f, rb->linear_damping));
								mp->SetAngularDamping(std::max(0.0f, rb->angular_damping));
							}
							rec.linear_damping = rb->linear_damping;
							rec.angular_damping = rb->angular_damping;
						}
					}

					// Push user transform mutations
					if (!vec3_nearly_equal(t->position, rec.last_position) ||
							!vec3_nearly_equal(t->rotation, rec.last_rotation)) {
						bi.SetPositionAndRotation(rec.body_id, to_jph(t->position),
								euler_deg_to_quat(t->rotation),
								rec.motion_type == MotionType::STATIC ? JPH::EActivation::DontActivate
																	  : JPH::EActivation::Activate);
						rec.last_position = t->position;
						rec.last_rotation = t->rotation;
					}

					// Push user velocity mutations
					if (rb && rec.motion_type != MotionType::STATIC) {
						if (!vec3_nearly_equal(rb->velocity, rec.last_velocity)) {
							bi.SetLinearVelocity(rec.body_id, to_jph(rb->velocity));
							rec.last_velocity = rb->velocity;
						}
						if (!vec3_nearly_equal(rb->angular_velocity, rec.last_angular_velocity)) {
							bi.SetAngularVelocity(rec.body_id, to_jph(rb->angular_velocity));
							rec.last_angular_velocity = rb->angular_velocity;
						}
					}
				}
			}

			// Apply accumulated forces, torques, and impulses for dynamic bodies
			BodyRecord& rec = it->second;
			if (rb && rec.motion_type == MotionType::DYNAMIC) {
				if (rb->force_acc.length_sq() > 1e-12f) {
					bi.AddForce(rec.body_id, to_jph(rb->force_acc));
				}
				if (rb->torque_acc.length_sq() > 1e-12f) {
					bi.AddTorque(rec.body_id, to_jph(rb->torque_acc));
				}
				if (rb->angular_impulse_acc.length_sq() > 1e-12f) {
					bi.AddAngularImpulse(rec.body_id, to_jph(rb->angular_impulse_acc));
				}
				for (const auto& pf : rb->positioned_forces) {
					bi.AddForce(rec.body_id, to_jph(pf.vector), to_jph(pf.point));
				}
				for (const auto& pi : rb->positioned_impulses) {
					bi.AddImpulse(rec.body_id, to_jph(pi.vector), to_jph(pi.point));
				}
			}
			if (rb) {
				rb->force_acc = gpukit::Vec3f::zero();
				rb->torque_acc = gpukit::Vec3f::zero();
				rb->angular_impulse_acc = gpukit::Vec3f::zero();
				rb->positioned_forces.clear();
				rb->positioned_impulses.clear();
			}
		}
	}

	void sync_to_registry(Registry& registry) {
		auto& bi = jolt_system->GetBodyInterface();
		for (auto& [entity, rec] : bodies) {
			if (rec.motion_type == MotionType::STATIC || !registry.is_valid(entity)) {
				continue;
			}
			Transform* t = registry.get<Transform>(entity);
			Rigidbody* rb = registry.get<Rigidbody>(entity);

			JPH::RVec3 pos;
			JPH::Quat rot;
			bi.GetPositionAndRotation(rec.body_id, pos, rot);

			if (t) {
				t->position = gpukit::Vec3f(static_cast<float>(pos.GetX()),
						static_cast<float>(pos.GetY()), static_cast<float>(pos.GetZ()));
				t->rotation = quat_to_euler_deg(rot);
				rec.last_position = t->position;
				rec.last_rotation = t->rotation;
			}
			if (rb) {
				rb->velocity = from_jph(bi.GetLinearVelocity(rec.body_id));
				rb->angular_velocity = from_jph(bi.GetAngularVelocity(rec.body_id));
				rec.last_velocity = rb->velocity;
				rec.last_angular_velocity = rb->angular_velocity;
			}
		}
	}

	template <typename TSettings>
	ConstraintHandle create_two_body_constraint(
			Registry& registry, Entity entity_a, Entity entity_b, TSettings& settings) {
		if (!initialized) {
			return INVALID_CONSTRAINT_HANDLE;
		}
		const bool has_a = is_entity_valid(entity_a);
		const bool has_b = is_entity_valid(entity_b);
		if (!has_a && !has_b) {
			return INVALID_CONSTRAINT_HANDLE;
		}

		const JPH::BodyID id_a = has_a ? ensure_body(registry, entity_a) : JPH::BodyID();
		const JPH::BodyID id_b = has_b ? ensure_body(registry, entity_b) : JPH::BodyID();
		if ((has_a && id_a.IsInvalid()) || (has_b && id_b.IsInvalid())) {
			return INVALID_CONSTRAINT_HANDLE;
		}

		JPH::Ref<JPH::Constraint> constraint;
		if (has_a && has_b) {
			const JPH::BodyID ids[2] = { id_a, id_b };
			JPH::BodyLockMultiWrite lock(jolt_system->GetBodyLockInterface(), ids, 2);
			JPH::Body* body_a = lock.GetBody(0);
			JPH::Body* body_b = lock.GetBody(1);
			if (!body_a || !body_b) {
				return INVALID_CONSTRAINT_HANDLE;
			}
			constraint = settings.Create(*body_a, *body_b);
		} else if (has_a) {
			JPH::BodyLockWrite lock(jolt_system->GetBodyLockInterface(), id_a);
			if (!lock.Succeeded()) {
				return INVALID_CONSTRAINT_HANDLE;
			}
			constraint = settings.Create(lock.GetBody(), JPH::Body::sFixedToWorld);
		} else {
			JPH::BodyLockWrite lock(jolt_system->GetBodyLockInterface(), id_b);
			if (!lock.Succeeded()) {
				return INVALID_CONSTRAINT_HANDLE;
			}
			constraint = settings.Create(JPH::Body::sFixedToWorld, lock.GetBody());
		}

		if (!constraint) {
			return INVALID_CONSTRAINT_HANDLE;
		}

		jolt_system->AddConstraint(constraint.GetPtr());
		auto& bi = jolt_system->GetBodyInterface();
		if (!id_a.IsInvalid()) {
			bi.ActivateBody(id_a);
		}
		if (!id_b.IsInvalid()) {
			bi.ActivateBody(id_b);
		}

		const ConstraintHandle handle = next_constraint_handle++;
		constraints.emplace(handle, ConstraintRecord{ constraint, entity_a, entity_b });
		return handle;
	}
};

PhysicsSystem::PhysicsSystem() : _impl(std::make_unique<Impl>()) { _impl->init(_gravity); }

PhysicsSystem::PhysicsSystem(GpuContext& ctx) : _impl(std::make_unique<Impl>()) {
	(void)ctx;
	_impl->init(_gravity);
}

PhysicsSystem::~PhysicsSystem() {
	if (_impl) {
		_impl->shutdown();
	}
}

void PhysicsSystem::on_init(Registry& /*registry*/) {
	_accumulator = 0.0f;
	_contacts.clear();
	_impl->init(_gravity);
}

void PhysicsSystem::on_destroy(Registry& /*registry*/) {
	_contacts.clear();
	if (_impl) {
		_impl->shutdown();
	}
}

void PhysicsSystem::set_gravity(const gpukit::Vec3f& gravity) {
	_gravity = gravity;
	if (_impl && _impl->jolt_system) {
		_impl->jolt_system->SetGravity(to_jph(_gravity));
	}
}

const gpukit::Vec3f& PhysicsSystem::get_gravity() const { return _gravity; }

void PhysicsSystem::set_fixed_timestep(float fixed_dt) {
	if (fixed_dt > 0.0f) {
		_fixed_dt = fixed_dt;
	}
}

float PhysicsSystem::get_fixed_timestep() const { return _fixed_dt; }

void PhysicsSystem::set_collision_steps(int steps) { _collision_steps = std::max(1, steps); }

int PhysicsSystem::get_collision_steps() const { return _collision_steps; }

const std::vector<ContactEvent>& PhysicsSystem::get_contacts() const { return _contacts; }

void PhysicsSystem::on_update(Registry& registry, float dt) {
	if (dt <= 0.0f || !_impl || !_impl->initialized) {
		return;
	}

	_contacts.clear();

	constexpr float MAX_DT = 0.25f;
	_accumulator += std::min(dt, MAX_DT);

	// Always sync even if accumulator < _fixed_dt so raycasts / body creation stay fresh
	if (_accumulator < _fixed_dt) {
		_impl->sync_from_registry(registry);
		return;
	}

	while (_accumulator >= _fixed_dt) {
		_impl->sync_from_registry(registry);
		_impl->contact_collector.clear();
		_impl->jolt_system->Update(
				_fixed_dt, _collision_steps, _impl->temp_allocator.get(), _impl->job_system.get());
		_impl->contact_collector.drain(_contacts);
		_impl->sync_to_registry(registry);
		_accumulator -= _fixed_dt;
	}
}

std::optional<RaycastHit> PhysicsSystem::raycast(
		const gpukit::Vec3f& origin, const gpukit::Vec3f& direction, float max_distance) const {
	if (!_impl || !_impl->initialized || max_distance <= 0.0f) {
		return std::nullopt;
	}
	const float len = direction.length();
	if (len <= 1e-6f) {
		return std::nullopt;
	}
	const gpukit::Vec3f dir = direction / len;

	const JPH::RRayCast ray(to_jph(origin), to_jph(dir * max_distance));
	JPH::RayCastResult hit;
	if (!_impl->jolt_system->GetNarrowPhaseQuery().CastRay(ray, hit)) {
		return std::nullopt;
	}

	JPH::BodyLockRead lock(_impl->jolt_system->GetBodyLockInterface(), hit.mBodyID);
	if (!lock.Succeeded()) {
		return std::nullopt;
	}

	const JPH::Body& body = lock.GetBody();
	const JPH::RVec3 hit_pos = ray.GetPointOnRay(hit.mFraction);
	const JPH::Vec3 normal = body.GetWorldSpaceSurfaceNormal(hit.mSubShapeID2, hit_pos);

	RaycastHit result;
	result.entity = static_cast<Entity>(body.GetUserData());
	result.point = gpukit::Vec3f(static_cast<float>(hit_pos.GetX()),
			static_cast<float>(hit_pos.GetY()), static_cast<float>(hit_pos.GetZ()));
	result.normal = from_jph(normal);
	result.distance = hit.mFraction * max_distance;
	return result;
}

ConstraintHandle PhysicsSystem::add_fixed_constraint(
		Registry& registry, const FixedConstraintDesc& desc) {
	JPH::FixedConstraintSettings settings;
	settings.mSpace = JPH::EConstraintSpace::WorldSpace;
	settings.mAutoDetectPoint = desc.auto_detect_point;
	if (!desc.auto_detect_point) {
		settings.mPoint1 = settings.mPoint2 = to_jph(desc.point);
	}
	return _impl->create_two_body_constraint(registry, desc.entity_a, desc.entity_b, settings);
}

ConstraintHandle PhysicsSystem::add_point_constraint(
		Registry& registry, const PointConstraintDesc& desc) {
	JPH::PointConstraintSettings settings;
	settings.mSpace = JPH::EConstraintSpace::WorldSpace;
	settings.mPoint1 = settings.mPoint2 = to_jph(desc.point);
	return _impl->create_two_body_constraint(registry, desc.entity_a, desc.entity_b, settings);
}

ConstraintHandle PhysicsSystem::add_hinge_constraint(
		Registry& registry, const HingeConstraintDesc& desc) {
	const JPH::Vec3 axis = to_jph(desc.hinge_axis).NormalizedOr(JPH::Vec3::sAxisY());
	const JPH::Vec3 normal = make_perpendicular(axis);

	JPH::HingeConstraintSettings settings;
	settings.mSpace = JPH::EConstraintSpace::WorldSpace;
	settings.mPoint1 = settings.mPoint2 = to_jph(desc.point);
	settings.mHingeAxis1 = settings.mHingeAxis2 = axis;
	settings.mNormalAxis1 = settings.mNormalAxis2 = normal;
	settings.mLimitsMin = desc.limits_min;
	settings.mLimitsMax = desc.limits_max;
	settings.mMaxFrictionTorque = desc.max_friction_torque;
	return _impl->create_two_body_constraint(registry, desc.entity_a, desc.entity_b, settings);
}

ConstraintHandle PhysicsSystem::add_slider_constraint(
		Registry& registry, const SliderConstraintDesc& desc) {
	const JPH::Vec3 axis = to_jph(desc.slider_axis).NormalizedOr(JPH::Vec3::sAxisX());

	JPH::SliderConstraintSettings settings;
	settings.mSpace = JPH::EConstraintSpace::WorldSpace;
	settings.mAutoDetectPoint = true;
	settings.SetSliderAxis(axis);
	settings.mLimitsMin = desc.limits_min;
	settings.mLimitsMax = desc.limits_max;
	settings.mMaxFrictionForce = desc.max_friction_force;
	return _impl->create_two_body_constraint(registry, desc.entity_a, desc.entity_b, settings);
}

ConstraintHandle PhysicsSystem::add_distance_constraint(
		Registry& registry, const DistanceConstraintDesc& desc) {
	JPH::DistanceConstraintSettings settings;
	settings.mSpace = JPH::EConstraintSpace::WorldSpace;
	settings.mPoint1 = to_jph(desc.point_a);
	settings.mPoint2 = to_jph(desc.point_b);
	settings.mMinDistance = desc.min_distance;
	settings.mMaxDistance = desc.max_distance;
	if (desc.spring_frequency > 0.0f) {
		settings.mLimitsSpringSettings.mMode = JPH::ESpringMode::FrequencyAndDamping;
		settings.mLimitsSpringSettings.mFrequency = desc.spring_frequency;
		settings.mLimitsSpringSettings.mDamping = desc.spring_damping;
	}
	return _impl->create_two_body_constraint(registry, desc.entity_a, desc.entity_b, settings);
}

ConstraintHandle PhysicsSystem::add_cone_constraint(
		Registry& registry, const ConeConstraintDesc& desc) {
	const JPH::Vec3 axis = to_jph(desc.twist_axis).NormalizedOr(JPH::Vec3::sAxisY());

	JPH::ConeConstraintSettings settings;
	settings.mSpace = JPH::EConstraintSpace::WorldSpace;
	settings.mPoint1 = settings.mPoint2 = to_jph(desc.point);
	settings.mTwistAxis1 = settings.mTwistAxis2 = axis;
	settings.mHalfConeAngle = desc.half_cone_angle;
	return _impl->create_two_body_constraint(registry, desc.entity_a, desc.entity_b, settings);
}

bool PhysicsSystem::remove_constraint(ConstraintHandle handle) {
	if (!_impl || !_impl->jolt_system) {
		return false;
	}
	auto it = _impl->constraints.find(handle);
	if (it == _impl->constraints.end()) {
		return false;
	}
	_impl->jolt_system->RemoveConstraint(it->second.constraint.GetPtr());
	_impl->constraints.erase(it);
	return true;
}

void PhysicsSystem::clear_constraints() {
	if (_impl) {
		_impl->clear_constraints();
	}
}

size_t PhysicsSystem::get_constraint_count() const {
	return _impl ? _impl->constraints.size() : 0;
}

} //namespace glsim

#else // !GL_USE_JOLT_PHYSICS

namespace glsim {

struct PhysicsSystem::Impl {};

PhysicsSystem::PhysicsSystem() : _impl(std::make_unique<Impl>()) {}
PhysicsSystem::PhysicsSystem(GpuContext& ctx) : _impl(std::make_unique<Impl>()) { (void)ctx; }
PhysicsSystem::~PhysicsSystem() = default;

void PhysicsSystem::on_init(Registry& /*registry*/) { _accumulator = 0.0f; }
void PhysicsSystem::on_update(Registry& /*registry*/, float /*dt*/) {}
void PhysicsSystem::on_destroy(Registry& /*registry*/) { _contacts.clear(); }

void PhysicsSystem::set_gravity(const gpukit::Vec3f& gravity) { _gravity = gravity; }
const gpukit::Vec3f& PhysicsSystem::get_gravity() const { return _gravity; }
void PhysicsSystem::set_fixed_timestep(float fixed_dt) {
	if (fixed_dt > 0.0f) {
		_fixed_dt = fixed_dt;
	}
}
float PhysicsSystem::get_fixed_timestep() const { return _fixed_dt; }
void PhysicsSystem::set_collision_steps(int steps) { _collision_steps = std::max(1, steps); }
int PhysicsSystem::get_collision_steps() const { return _collision_steps; }
const std::vector<ContactEvent>& PhysicsSystem::get_contacts() const { return _contacts; }

std::optional<RaycastHit> PhysicsSystem::raycast(
		const gpukit::Vec3f& /*origin*/, const gpukit::Vec3f& /*direction*/,
		float /*max_distance*/) const {
	return std::nullopt;
}

ConstraintHandle PhysicsSystem::add_fixed_constraint(Registry&, const FixedConstraintDesc&) {
	return INVALID_CONSTRAINT_HANDLE;
}
ConstraintHandle PhysicsSystem::add_point_constraint(Registry&, const PointConstraintDesc&) {
	return INVALID_CONSTRAINT_HANDLE;
}
ConstraintHandle PhysicsSystem::add_hinge_constraint(Registry&, const HingeConstraintDesc&) {
	return INVALID_CONSTRAINT_HANDLE;
}
ConstraintHandle PhysicsSystem::add_slider_constraint(Registry&, const SliderConstraintDesc&) {
	return INVALID_CONSTRAINT_HANDLE;
}
ConstraintHandle PhysicsSystem::add_distance_constraint(Registry&, const DistanceConstraintDesc&) {
	return INVALID_CONSTRAINT_HANDLE;
}
ConstraintHandle PhysicsSystem::add_cone_constraint(Registry&, const ConeConstraintDesc&) {
	return INVALID_CONSTRAINT_HANDLE;
}
bool PhysicsSystem::remove_constraint(ConstraintHandle) { return false; }
void PhysicsSystem::clear_constraints() {}
size_t PhysicsSystem::get_constraint_count() const { return 0; }

} //namespace glsim

#endif // GL_USE_JOLT_PHYSICS
