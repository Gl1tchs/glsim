"""GPU context, windowing, rendering system, and camera controllers."""

from __future__ import annotations

import math as _math

from ._glsim import (
    CameraComponent,
    CameraProjection,
    Colormap,
    FieldPlaneComponent,
    GpuContext,
    Input,
    InstancedMeshComponent,
    KeyCode,
    LightComponent,
    LightType,
    LineBatchComponent,
    MaterialComponent,
    MeshComponent,
    MouseButton,
    PrimitiveType,
    RenderingSystem,
    Transform,
    Vec3f,
    Window,
)


class OrbitCamera:
    """Interactive orbit/pan/zoom controller for 3D perspective and 2D orthographic cameras."""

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
    ) -> None:
        self._transform = transform
        self._camera = camera
        self.target = target if target is not None else Vec3f(0.0, 0.0, 0.0)
        self.distance = max(distance, 0.1)
        self.yaw = yaw
        self.pitch = pitch
        self.orbit_speed = orbit_speed
        self.pan_speed = pan_speed
        self.zoom_speed = zoom_speed
        self._last_mouse: tuple[float, float] | None = None
        self.apply()

    def reset(
        self,
        target: Vec3f | None = None,
        distance: float = 20.0,
        yaw: float = 0.0,
        pitch: float = 0.0,
    ) -> None:
        self.target = target if target is not None else Vec3f(0.0, 0.0, 0.0)
        self.distance = max(distance, 0.1)
        self.yaw = yaw
        self.pitch = pitch
        self.apply()

    def apply(self) -> None:
        yaw_r = _math.radians(self.yaw)
        pitch_r = _math.radians(self.pitch)
        cos_p = _math.cos(pitch_r)
        offset = Vec3f(
            self.distance * cos_p * _math.sin(yaw_r),
            self.distance * _math.sin(pitch_r),
            self.distance * cos_p * _math.cos(yaw_r),
        )
        self._transform.position = Vec3f(
            self.target.x + offset.x,
            self.target.y + offset.y,
            self.target.z + offset.z,
        )
        self._transform.rotation = Vec3f(-self.pitch, self.yaw, 0.0)

    def update(self, dt: float) -> None:
        mouse = Input.get_mouse_position()
        cur = (float(mouse.x), float(mouse.y))
        if self._last_mouse is None:
            self._last_mouse = cur
            return

        dx = cur[0] - self._last_mouse[0]
        dy = cur[1] - self._last_mouse[1]
        self._last_mouse = cur

        is_ortho = (
            self._camera is not None and self._camera.projection == CameraProjection.ORTHOGRAPHIC
        )

        if not is_ortho and Input.is_mouse_pressed(MouseButton.LEFT):
            self.yaw -= dx * self.orbit_speed
            self.pitch = max(-89.0, min(89.0, self.pitch + dy * self.orbit_speed))

        if Input.is_mouse_pressed(MouseButton.RIGHT) or Input.is_mouse_pressed(MouseButton.MIDDLE):
            scale = self.pan_speed * (self.distance * 0.05)
            right = self._transform.get_right()
            up = self._transform.get_up()
            self.target = Vec3f(
                self.target.x - (right.x * dx - up.x * dy) * scale,
                self.target.y - (right.y * dx - up.y * dy) * scale,
                self.target.z - (right.z * dx - up.z * dy) * scale,
            )

        zoom_delta = 0.0
        if Input.is_key_pressed(KeyCode.Q) or Input.is_key_pressed(KeyCode.MINUS):
            zoom_delta += self.zoom_speed * dt
        if Input.is_key_pressed(KeyCode.E) or Input.is_key_pressed(KeyCode.EQUALS):
            zoom_delta -= self.zoom_speed * dt

        if zoom_delta != 0.0:
            factor = _math.exp(zoom_delta)
            if is_ortho and self._camera is not None:
                self._camera.zoom_level = max(0.05, self._camera.zoom_level * factor)
            else:
                self.distance = max(0.5, self.distance * factor)

        self.apply()


__all__ = [
    "GpuContext",
    "Window",
    "RenderingSystem",
    "OrbitCamera",
    "PrimitiveType",
    "Colormap",
    "MeshComponent",
    "InstancedMeshComponent",
    "FieldPlaneComponent",
    "LineBatchComponent",
    "MaterialComponent",
    "CameraProjection",
    "CameraComponent",
    "LightType",
    "LightComponent",
]
