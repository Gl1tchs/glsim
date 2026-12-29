"""Tests for rigid-body gravity, impulses, collisions, angular motion, constraints, and raycasts."""

from __future__ import annotations

import os
import sys
import unittest

from glsim import (
    INVALID_CONSTRAINT_HANDLE,
    ColliderComponent,
    ColliderType,
    DistanceConstraintDesc,
    PhysicsSystem,
    Registry,
    RigidbodyComponent,
    TransformComponent,
    Vec3f,
)


class TestPhysicsSystem(unittest.TestCase):
    def setUp(self) -> None:
        self.reg = Registry()
        self.physics = PhysicsSystem()
        self.physics.on_init(self.reg)

    def tearDown(self) -> None:
        self.physics.on_destroy(self.reg)

    def test_gravity_and_impulse(self) -> None:
        e = self.reg.spawn()
        rb = self.reg.add_component(e, RigidbodyComponent)
        rb.use_gravity = True
        rb.linear_damping = 0.0

        for _ in range(60):
            self.physics.on_update(self.reg, 1.0 / 60.0)

        self.assertLess(self.reg.get_component(e, TransformComponent).position.y, -4.0)

        rb.add_impulse(Vec3f(0.0, 20.0, 0.0))
        self.assertGreater(rb.velocity.y, 0.0)

    def test_sphere_collision(self) -> None:
        a = self.reg.spawn()
        self.reg.add_component(a, TransformComponent).position = Vec3f(-0.4, 0.0, 0.0)
        rba = self.reg.add_component(a, RigidbodyComponent)
        rba.use_gravity = False
        rba.velocity = Vec3f(2.0, 0.0, 0.0)
        rba.restitution = 1.0
        ca = self.reg.add_component(a, ColliderComponent)
        ca.type = ColliderType.SPHERE
        ca.radius = 0.5

        b = self.reg.spawn()
        self.reg.add_component(b, TransformComponent).position = Vec3f(0.4, 0.0, 0.0)
        rbb = self.reg.add_component(b, RigidbodyComponent)
        rbb.use_gravity = False
        rbb.velocity = Vec3f(-2.0, 0.0, 0.0)
        rbb.restitution = 1.0
        cb = self.reg.add_component(b, ColliderComponent)
        cb.type = ColliderType.SPHERE
        cb.radius = 0.5

        self.physics.on_update(self.reg, 1.0 / 60.0)

        self.assertLess(rba.velocity.x, 0.0)
        self.assertGreater(rbb.velocity.x, 0.0)
        self.assertGreater(len(self.physics.get_contacts()), 0)

    def test_angular_velocity_and_constraints(self) -> None:
        anchor = self.reg.spawn()
        self.reg.add_component(anchor, TransformComponent).position = Vec3f(0.0, 5.0, 0.0)
        rba = self.reg.add_component(anchor, RigidbodyComponent)
        rba.is_static = True
        ca = self.reg.add_component(anchor, ColliderComponent)
        ca.type = ColliderType.SPHERE
        ca.radius = 0.2

        bob = self.reg.spawn()
        tb = self.reg.add_component(bob, TransformComponent)
        tb.position = Vec3f(2.0, 5.0, 0.0)
        rbb = self.reg.add_component(bob, RigidbodyComponent)
        rbb.use_gravity = True
        rbb.add_angular_impulse(Vec3f(0.0, 1.0, 0.0))
        cb = self.reg.add_component(bob, ColliderComponent)
        cb.type = ColliderType.SPHERE
        cb.radius = 0.25

        desc = DistanceConstraintDesc()
        desc.entity_a = anchor
        desc.entity_b = bob
        desc.point_a = Vec3f(0.0, 5.0, 0.0)
        desc.point_b = Vec3f(2.0, 5.0, 0.0)
        desc.min_distance = 2.0
        desc.max_distance = 2.0

        handle = self.physics.add_distance_constraint(self.reg, desc)
        self.assertNotEqual(handle, INVALID_CONSTRAINT_HANDLE)
        self.assertEqual(self.physics.get_constraint_count(), 1)

        for _ in range(30):
            self.physics.on_update(self.reg, 1.0 / 60.0)

        self.assertLess(tb.position.y, 5.0)
        self.assertGreater(abs(rbb.angular_velocity.y), 0.1)

        hit = self.physics.raycast(Vec3f(0.0, 5.0, 5.0), Vec3f(0.0, 0.0, -1.0))
        self.assertIsNotNone(hit)
        assert hit is not None
        self.assertEqual(hit.entity, anchor)

        self.assertTrue(self.physics.remove_constraint(handle))
        self.assertEqual(self.physics.get_constraint_count(), 0)


if __name__ == "__main__":
    if "-d" in sys.argv or "--debug" in sys.argv:
        print(os.getpid(), end="")
        input()

    unittest.main()
