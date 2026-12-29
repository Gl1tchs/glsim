from __future__ import annotations

from enum import IntEnum
from typing import overload

from .components import (
    Collider as Collider,
    ColliderComponent as ColliderComponent,
    ColliderType as ColliderType,
    MotionType as MotionType,
    Rigidbody as Rigidbody,
    RigidbodyComponent as RigidbodyComponent,
)
from .ecs import EntityID, Registry, System
from .math import Vec3f
from .rendering import GpuContext

INVALID_CONSTRAINT_HANDLE: int

class ContactEvent:
    @property
    def entity_a(self) -> EntityID: ...
    @property
    def entity_b(self) -> EntityID: ...
    @property
    def point(self) -> Vec3f: ...
    @property
    def normal(self) -> Vec3f: ...
    @property
    def penetration(self) -> float: ...
    @property
    def is_trigger(self) -> bool: ...

class RaycastHit:
    @property
    def entity(self) -> EntityID: ...
    @property
    def point(self) -> Vec3f: ...
    @property
    def normal(self) -> Vec3f: ...
    @property
    def distance(self) -> float: ...

class ConstraintType(IntEnum):
    FIXED = 0
    POINT = 1
    HINGE = 2
    SLIDER = 3
    DISTANCE = 4
    CONE = 5

class FixedConstraintDesc:
    entity_a: EntityID
    entity_b: EntityID
    auto_detect_point: bool
    point: Vec3f
    def __init__(self) -> None: ...

class PointConstraintDesc:
    entity_a: EntityID
    entity_b: EntityID
    point: Vec3f
    def __init__(self) -> None: ...

class HingeConstraintDesc:
    entity_a: EntityID
    entity_b: EntityID
    point: Vec3f
    hinge_axis: Vec3f
    limits_min: float
    limits_max: float
    max_friction_torque: float
    def __init__(self) -> None: ...

class SliderConstraintDesc:
    entity_a: EntityID
    entity_b: EntityID
    slider_axis: Vec3f
    limits_min: float
    limits_max: float
    max_friction_force: float
    def __init__(self) -> None: ...

class DistanceConstraintDesc:
    entity_a: EntityID
    entity_b: EntityID
    point_a: Vec3f
    point_b: Vec3f
    min_distance: float
    max_distance: float
    spring_frequency: float
    spring_damping: float
    def __init__(self) -> None: ...

class ConeConstraintDesc:
    entity_a: EntityID
    entity_b: EntityID
    point: Vec3f
    twist_axis: Vec3f
    half_cone_angle: float
    def __init__(self) -> None: ...

class PhysicsSystem(System):
    @overload
    def __init__(self) -> None: ...
    @overload
    def __init__(self, gpu: GpuContext) -> None: ...
    def on_init(self, registry: Registry) -> None: ...
    def on_update(self, registry: Registry, dt: float) -> None: ...
    def on_destroy(self, registry: Registry) -> None: ...
    def set_gravity(self, gravity: Vec3f) -> None: ...
    def get_gravity(self) -> Vec3f: ...
    def set_fixed_timestep(self, fixed_dt: float) -> None: ...
    def get_fixed_timestep(self) -> float: ...
    def set_collision_steps(self, steps: int) -> None: ...
    def get_collision_steps(self) -> int: ...
    def get_contacts(self) -> list[ContactEvent]: ...
    def raycast(
        self, origin: Vec3f, direction: Vec3f, max_distance: float = 1000.0
    ) -> RaycastHit | None: ...
    def add_fixed_constraint(
        self, registry: Registry, desc: FixedConstraintDesc
    ) -> int: ...
    def add_point_constraint(
        self, registry: Registry, desc: PointConstraintDesc
    ) -> int: ...
    def add_hinge_constraint(
        self, registry: Registry, desc: HingeConstraintDesc
    ) -> int: ...
    def add_slider_constraint(
        self, registry: Registry, desc: SliderConstraintDesc
    ) -> int: ...
    def add_distance_constraint(
        self, registry: Registry, desc: DistanceConstraintDesc
    ) -> int: ...
    def add_cone_constraint(
        self, registry: Registry, desc: ConeConstraintDesc
    ) -> int: ...
    def remove_constraint(self, handle: int) -> bool: ...
    def clear_constraints(self) -> None: ...
    def get_constraint_count(self) -> int: ...
