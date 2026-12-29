"""Built-in ECS component proxies and enums."""

from __future__ import annotations

from ._glsim import (
    CameraComponent,
    CameraProjection,
    Collider,
    ColliderComponent,
    ColliderType,
    Colormap,
    FieldPlaneComponent,
    InstancedMeshComponent,
    LightComponent,
    LightType,
    LineBatchComponent,
    MaterialComponent,
    MeshComponent,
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
    "Colormap",
    "MeshComponent",
    "MaterialComponent",
    "CameraProjection",
    "CameraComponent",
    "LightType",
    "LightComponent",
    "Rigidbody",
    "RigidbodyComponent",
    "ColliderType",
    "Collider",
    "ColliderComponent",
    "InstancedMeshComponent",
    "FieldPlaneComponent",
    "LineBatchComponent",
]
