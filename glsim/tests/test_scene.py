import unittest

from glsim import (
    CameraComponent,
    CameraProjection,
    ColliderComponent,
    Color,
    COLOR_RED,
    COLOR_WHITE,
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
