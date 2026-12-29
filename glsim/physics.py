"""Rigid-body physics system and physics components."""

from __future__ import annotations

from ._glsim import (
    Collider,
    ColliderComponent,
    ColliderType,
    PhysicsSystem,
    Rigidbody,
    RigidbodyComponent,
)

__all__ = [
    "PhysicsSystem",
    "Rigidbody",
    "RigidbodyComponent",
    "ColliderType",
    "Collider",
    "ColliderComponent",
]
