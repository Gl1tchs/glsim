"""Interactive graphics and physics smoke test (supports --headless)."""

from __future__ import annotations

import os
import sys
import time

from glsim import (
    CameraComponent,
    EventType,
    GpuContext,
    Input,
    KeyCode,
    MeshComponent,
    PhysicsSystem,
    PrimitiveType,
    RenderingSystem,
    RigidbodyComponent,
    TransformComponent,
    Vec2u,
    Vec3f,
    Window,
    WindowMinimizeEvent,
    World,
    subscribe_event,
)


def on_window_minimize(_: WindowMinimizeEvent) -> None:
    print("Window Minimized")


def main() -> None:
    gpu = GpuContext()

    world = World()

    window = None
    if "--headless" not in sys.argv:
        window = Window(gpu, Vec2u(800, 600), "Hello glsim")
        world.add_system(RenderingSystem(gpu, window))

        subscribe_event(EventType.WINDOW_MINIMIZE, on_window_minimize)

    # Setup camera
    c = world.spawn()
    world.add_component(c, TransformComponent).position.z = 5
    world.add_component(c, CameraComponent)

    # Create a sphere
    e = world.spawn()
    mc = world.add_component(e, MeshComponent)
    mc.primitive_type = PrimitiveType.SPHERE

    t = world.get_component(e, TransformComponent)
    t.position.z = -2
    t.scale = Vec3f(0.25, 0.25, 0.25)

    rb = world.add_component(e, RigidbodyComponent)
    rb.use_gravity = False

    world.add_system(PhysicsSystem(gpu))

    last = time.time()
    while True:
        if window and window.should_close():
            break

        curr = time.time()
        dt = curr - last

        if window:
            window.poll_events()

            if Input.is_key_pressed(KeyCode.D):
                rb.force_acc.x += 1.0

            if Input.is_key_pressed(KeyCode.A):
                rb.force_acc.x -= 1.0

            if Input.is_key_pressed(KeyCode.W):
                rb.force_acc.y += 1.0

            if Input.is_key_pressed(KeyCode.S):
                rb.force_acc.y -= 1.0

        world.update(dt)
        last = curr

    world.cleanup()
    world.clear()


if __name__ == "__main__":
    if "-d" in sys.argv or "--debug" in sys.argv:
        # wait for debugger
        print(os.getpid(), end="")
        input()

    main()
