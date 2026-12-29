"""Tests for rigid-body gravity, impulses, and sphere collisions."""

from __future__ import annotations

import os
import sys
import unittest

from glsim import (
    ColliderComponent,
    ColliderType,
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


if __name__ == "__main__":
    if "-d" in sys.argv or "--debug" in sys.argv:
        print(os.getpid(), end="")
        input()

    unittest.main()
