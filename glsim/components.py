"""Built-in ECS component proxies and enums."""

from __future__ import annotations

from ._glsim import (
    CameraComponent,
    CameraProjection,
    Collider,
    ColliderComponent,
    ColliderType,
    InstancedMeshComponent,
    LightComponent,
    LightType,
    MaterialComponent,
    MeshComponent,
    MotionType,
    PrimitiveType,
    Rigidbody,
    RigidbodyComponent,
    Transform,
    TransformComponent,
)

__all__ = [
    "Transform",
    "TransformComponent",
    "PrimitiveType",
    "MeshComponent",
    "MaterialComponent",
    "CameraProjection",
    "CameraComponent",
    "LightType",
    "LightComponent",
    "MotionType",
    "Rigidbody",
    "RigidbodyComponent",
    "ColliderType",
    "Collider",
    "ColliderComponent",
    "InstancedMeshComponent",
]
