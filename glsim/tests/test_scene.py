"""Tests for registry, math types, component proxies, instancing, and batch ECS fields."""

from __future__ import annotations

import unittest

from glsim import (
    COLOR_RED,
    COLOR_WHITE,
    CameraComponent,
    CameraProjection,
    ColliderComponent,
    Color,
    Entity,
    LightComponent,
    LightType,
    Mat4,
    MaterialComponent,
    MeshComponent,
    PrimitiveType,
    Registry,
    RigidbodyComponent,
    Timer,
    TransformComponent,
    Vec2f,
    Vec2u,
    Vec3f,
    Vec4f,
    World,
)


class TestScene(unittest.TestCase):
    def test_registry(self) -> None:
        reg = Registry()

        e1 = reg.spawn()
        self.assertEqual(Entity.get_index(e1), 0)

        e2 = reg.spawn()
        self.assertEqual(Entity.get_index(e2), 1)

        self.assertTrue(reg.is_valid(e1))
        self.assertEqual(len(reg.entities()), 2)

        reg.despawn(e1)
        self.assertFalse(reg.is_valid(e1))
        self.assertEqual(len(reg.entities()), 1)

    def test_math_and_color(self) -> None:
        a = Vec3f(1.0, 2.0, 3.0)
        b = Vec3f(4.0, 5.0, 6.0)
        c = a + b
        self.assertAlmostEqual(c.x, 5.0)
        self.assertAlmostEqual(c.y, 7.0)
        self.assertAlmostEqual(c.z, 9.0)
        self.assertAlmostEqual(a.dot(b), 32.0)
        self.assertEqual(Vec3f.right().cross(Vec3f.up()), Vec3f(0.0, 0.0, 1.0))

        v4 = Vec4f(1.0, 2.0, 3.0, 4.0)
        self.assertAlmostEqual(v4.dot(v4), 30.0)

        m = Mat4(1.0)
        self.assertEqual(m * m, m)

        self.assertEqual(COLOR_WHITE, Color(1.0, 1.0, 1.0, 1.0))
        self.assertEqual(COLOR_RED.r, 1.0)
        self.assertEqual(Vec2u(800, 600).x, 800)
        self.assertAlmostEqual(Vec2f(3.0, 4.0).length(), 5.0)

    def test_components_and_mutable_proxies(self) -> None:
        world = World()
        c = world.spawn()

        self.assertFalse(world.has_component(c, TransformComponent))
        t = world.add_component(c, TransformComponent)
        t.position.z = 10.0
        self.assertTrue(world.has_component(c, TransformComponent))
        self.assertAlmostEqual(world.get_component(c, TransformComponent).position.z, 10.0)

        cam = world.add_component(c, CameraComponent)
        cam.projection = CameraProjection.ORTHOGRAPHIC
        cam.zoom_level = 2.5
        self.assertEqual(world.get_component(c, CameraComponent).projection, CameraProjection.ORTHOGRAPHIC)
        self.assertAlmostEqual(world.get_component(c, CameraComponent).zoom_level, 2.5)

        world.add_component(c, MeshComponent).primitive_type = PrimitiveType.CUBE
        world.add_component(c, MaterialComponent).base_color = COLOR_RED
        light = world.add_component(c, LightComponent)
        light.type = LightType.POINT
        light.intensity = 3.0
        world.add_component(c, RigidbodyComponent).mass = 2.0
        world.add_component(c, ColliderComponent).radius = 1.5

        self.assertEqual(world.get_component(c, MeshComponent).primitive_type, PrimitiveType.CUBE)
        self.assertEqual(world.get_component(c, MaterialComponent).base_color, COLOR_RED)
        self.assertEqual(world.get_component(c, LightComponent).type, LightType.POINT)
        self.assertAlmostEqual(world.get_component(c, LightComponent).intensity, 3.0)
        self.assertAlmostEqual(world.get_component(c, RigidbodyComponent).mass, 2.0)
        self.assertAlmostEqual(world.get_component(c, ColliderComponent).radius, 1.5)

        self.assertTrue(world.remove_component(c, LightComponent))
        self.assertFalse(world.has_component(c, LightComponent))
        with self.assertRaises(RuntimeError):
            world.get_component(c, LightComponent)

    def test_timer(self) -> None:
        timer = Timer()
        timer.tick()
        self.assertGreaterEqual(timer.get_delta_time(), 0.0)
        self.assertGreaterEqual(timer.get_total_time(), 0.0)

    def test_instanced_mesh_mlx_and_numpy(self) -> None:
        from glsim.components import InstancedMeshComponent
        from glsim.rendering import GpuContext

        gpu = GpuContext()
        gpu.select()

        world = World()
        e = world.spawn()
        inst = world.add_component(e, InstancedMeshComponent)
        inst.primitive_type = PrimitiveType.SPHERE

        try:
            import mlx.core as mx

            # Exercises MLX float32 array upload and readback
            pos = mx.arange(192, dtype=mx.float32).reshape(64, 3)
            colors = mx.ones((64, 4), dtype=mx.float32)
            inst.set_scales(0.25)
            inst.set_positions(pos)
            inst.set_colors(colors)
            self.assertEqual(inst.count, 64)
            got = inst.get_positions("mlx")
            self.assertAlmostEqual(float(got[0, 0]), 0.0, places=4)
            self.assertAlmostEqual(float(got[1, 2]), 5.0, places=4)
            self.assertAlmostEqual(float(got[63, 2]), 191.0, places=4)
        except ImportError:
            pass

        try:
            import numpy as np

            # Exercises single-pass NumPy path + float64 auto-conversion + (N, 4, 4) transforms
            pos_np = np.zeros((32, 3), dtype=np.float64)
            scales_np = np.ones((32,), dtype=np.float32)
            colors_np = np.ones((32, 3), dtype=np.float32)
            inst.set_positions(pos_np)
            inst.set_scales(scales_np)
            inst.set_colors(colors_np)
            self.assertEqual(inst.count, 32)

            mats = np.broadcast_to(np.eye(4, dtype=np.float32), (16, 4, 4)).copy()
            inst.set_transforms(mats)
            self.assertEqual(inst.count, 16)
        except ImportError:
            pass

        world.clear()

    def test_batch_ecs_fields(self) -> None:
        from glsim import get_array_backend, set_array_backend

        try:
            import mlx.core as mx

            backend = "mlx"
            new_pos = mx.arange(30, dtype=mx.float32).reshape(10, 3)
            masses = mx.full((10,), 3.5, dtype=mx.float32)
        except ImportError:
            import numpy as np

            backend = "numpy"
            new_pos = np.arange(30, dtype=np.float32).reshape(10, 3)
            masses = np.full((10,), 3.5, dtype=np.float32)

        try:
            set_array_backend(backend)
            self.assertEqual(get_array_backend(), backend)

            world = World()
            entities = world.spawn_batch(10)
            self.assertEqual(len(entities), 10)
            world.add_components(entities, TransformComponent)
            world.add_components(entities, RigidbodyComponent)

            world.set_field(TransformComponent, "position", new_pos, entities)

            got_pos = world.get_field(TransformComponent, "position", entities)
            self.assertEqual(got_pos.shape, (10, 3))
            self.assertAlmostEqual(float(got_pos[2, 1]), 7.0, places=4)

            world.set_field(RigidbodyComponent, "mass", masses, entities)
            got_masses = world.get_field(RigidbodyComponent, "mass", entities)
            self.assertAlmostEqual(float(got_masses[0]), 3.5, places=4)
        finally:
            set_array_backend("auto")

    def test_field_plane_lines_and_orbit_camera(self) -> None:
        try:
            import mlx.core as xp
        except ImportError:
            import numpy as xp

        from glsim.components import (
            CameraComponent,
            Colormap,
            FieldPlaneComponent,
            InstancedMeshComponent,
            LineBatchComponent,
            PrimitiveType,
        )
        from glsim.math import Color, Vec2f
        from glsim.rendering import GpuContext, OrbitCamera

        gpu = GpuContext()
        gpu.select()

        world = World()

        # FieldPlaneComponent
        fp_ent = world.spawn()
        fp = world.add_component(fp_ent, FieldPlaneComponent)
        fp.size = Vec2f(16.0, 9.0)
        fp.colormap = Colormap.INFERNO
        fp.vmin = -1.0
        fp.vmax = 1.0
        fp.additive = True
        fp.set_values(xp.zeros((32, 48), dtype=xp.float32))
        fp.set_overlay(xp.ones((32, 48), dtype=xp.float32))
        self.assertEqual(fp.width, 48)
        self.assertEqual(fp.height, 32)
        fp.clear_overlay()

        # LineBatchComponent
        lb_ent = world.spawn()
        lb = world.add_component(lb_ent, LineBatchComponent)
        lb.additive = True
        lb.set_polyline(xp.array([[0, 0, 0], [1, 0, 0], [2, 1, 0]], dtype=xp.float32))
        self.assertEqual(lb.vertex_count, 4)
        lb.set_color(Color(0.2, 0.9, 1.0, 1.0))
        lb.set_segments(xp.zeros((6, 3), dtype=xp.float32))
        self.assertEqual(lb.vertex_count, 6)

        # Arrow primitive + set_directions
        arrow_ent = world.spawn()
        arrows = world.add_component(arrow_ent, InstancedMeshComponent)
        arrows.primitive_type = PrimitiveType.ARROW
        arrows.set_directions(xp.array([[1, 0, 0], [0, 1, 0]], dtype=xp.float32))
        arrows.set_positions(xp.array([[0, 0, 0], [1, 1, 0]], dtype=xp.float32))
        self.assertEqual(arrows.count, 2)

        # OrbitCamera
        cam_ent = world.spawn()
        cam_t = world.add_component(cam_ent, TransformComponent)
        cam_c = world.add_component(cam_ent, CameraComponent)
        orbit = OrbitCamera(cam_t, cam_c, distance=15.0, yaw=0.0, pitch=0.0)
        self.assertAlmostEqual(cam_t.position.z, 15.0, places=4)
        orbit.reset(distance=10.0)
        self.assertAlmostEqual(cam_t.position.z, 10.0, places=4)

        world.clear()
