"""Aggregated unit test runner for glsim."""

from __future__ import annotations

import unittest

from glsim.tests.test_ecs import TestECS
from glsim.tests.test_physics import TestPhysicsSystem
from glsim.tests.test_scene import TestScene

__all__ = ["TestECS", "TestPhysicsSystem", "TestScene"]

if __name__ == "__main__":
    unittest.main()
