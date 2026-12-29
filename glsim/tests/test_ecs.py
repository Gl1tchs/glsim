"""Tests for Python-defined ECS System lifecycle in World."""

from __future__ import annotations

import os
import sys
import unittest

from glsim import Registry, System, World


class MySystem(System):
    def __init__(self) -> None:
        super().__init__()
        self.events: list[str] = []
        self.last_dt: float = 0.0

    def on_init(self, registry: Registry) -> None:
        self.events.append("init")

    def on_update(self, registry: Registry, dt: float) -> None:
        self.events.append("update")
        self.last_dt = dt

    def on_destroy(self, registry: Registry) -> None:
        self.events.append("destroy")


class TestECS(unittest.TestCase):
    def test_ecs(self) -> None:
        world = World()
        system = MySystem()

        world.add_system(system)
        world.update(0.025)
        world.cleanup()

        self.assertEqual(system.events, ["init", "update", "destroy"])
        self.assertAlmostEqual(system.last_dt, 0.025, places=5)


if __name__ == "__main__":
    if "-d" in sys.argv or "--debug" in sys.argv:
        # Wait for debugger attachment
        print(os.getpid(), end="")
        input()

    unittest.main()
