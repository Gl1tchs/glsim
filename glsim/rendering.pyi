from __future__ import annotations

from .components import (
    CameraComponent as CameraComponent,
    CameraProjection as CameraProjection,
    Colormap as Colormap,
    FieldPlaneComponent as FieldPlaneComponent,
    InstancedMeshComponent as InstancedMeshComponent,
    LightComponent as LightComponent,
    LightType as LightType,
    LineBatchComponent as LineBatchComponent,
    MaterialComponent as MaterialComponent,
    MeshComponent as MeshComponent,
    PrimitiveType as PrimitiveType,
    Transform,
)
from .ecs import Registry, System
from .math import Color, Vec2u, Vec3f

class GpuContext:
    def __init__(self) -> None: ...
    def select(self) -> None: ...

class Window:
    def __init__(self, ctx: GpuContext, size: Vec2u, title: str) -> None: ...
    def should_close(self) -> bool: ...
    def get_size(self) -> Vec2u: ...
    def poll_events(self) -> None: ...

class RenderingSystem(System):
    def __init__(self, gpu: GpuContext, window: Window) -> None: ...
    @property
    def clear_color(self) -> Color: ...
    @clear_color.setter
    def clear_color(self, value: Color) -> None: ...
    @property
    def ambient_color(self) -> Color: ...
    @ambient_color.setter
    def ambient_color(self, value: Color) -> None: ...
    def on_init(self, registry: Registry) -> None: ...
    def on_update(self, registry: Registry, dt: float) -> None: ...
    def on_destroy(self, registry: Registry) -> None: ...

class OrbitCamera:
    target: Vec3f
    distance: float
    yaw: float
    pitch: float
    orbit_speed: float
    pan_speed: float
    zoom_speed: float
    def __init__(
        self,
        transform: Transform,
        camera: CameraComponent | None = None,
        target: Vec3f | None = None,
        distance: float = 20.0,
        yaw: float = 0.0,
        pitch: float = 0.0,
        orbit_speed: float = 0.25,
        pan_speed: float = 0.02,
        zoom_speed: float = 1.5,
    ) -> None: ...
    def reset(
        self,
        target: Vec3f | None = None,
        distance: float = 20.0,
        yaw: float = 0.0,
        pitch: float = 0.0,
    ) -> None: ...
    def apply(self) -> None: ...
    def update(self, dt: float) -> None: ...
