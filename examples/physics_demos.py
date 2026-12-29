"""Interactive Jolt Physics demos in glsim.

Controls:
    1       - 2D Double Pendulum
    2       - Elastic Net Simulation (catching a falling ball)
    3       - Wrecking Ball & Cube Tower
    SPACE   - Interact (nudge pendulum / drop ball onto net / launch wrecking ball)
    R       - Reset current scene
    ESC     - Quit

Run:
    python3 examples/physics_demos.py
    python3 examples/physics_demos.py --headless   # run smoke test of all 3 scenes
"""

from __future__ import annotations

import math
import sys
import time
from dataclasses import dataclass, field

from glsim import (
    COLOR_BLUE,
    COLOR_CYAN,
    COLOR_GRAY,
    COLOR_GREEN,
    COLOR_ORANGE,
    COLOR_RED,
    COLOR_WHITE,
    COLOR_YELLOW,
    CameraComponent,
    ColliderComponent,
    ColliderType,
    Color,
    DistanceConstraintDesc,
    Entity,
    EventType,
    GpuContext,
    KeyCode,
    KeyPressEvent,
    LightComponent,
    LightType,
    MaterialComponent,
    MeshComponent,
    PhysicsSystem,
    PrimitiveType,
    RenderingSystem,
    RigidbodyComponent,
    TransformComponent,
    Vec2u,
    Vec3f,
    Window,
    World,
    subscribe_event,
)


def _spawn_mesh_entity(
    world: World,
    primitive: PrimitiveType,
    position: Vec3f,
    scale: Vec3f,
    color: Color,
) -> Entity:
    e = world.spawn()
    t = world.add_component(e, TransformComponent)
    t.position = position
    t.scale = scale

    mesh = world.add_component(e, MeshComponent)
    mesh.primitive_type = primitive

    mat = world.add_component(e, MaterialComponent)
    mat.base_color = color
    return e


def _setup_lighting_and_camera(
    world: World,
    cam_pos: Vec3f,
    cam_rot: Vec3f | None = None,
) -> None:
    cam = world.spawn()
    cam_t = world.add_component(cam, TransformComponent)
    cam_t.position = cam_pos
    if cam_rot is not None:
        cam_t.rotation = cam_rot
    world.add_component(cam, CameraComponent)

    sun = world.spawn()
    sun_t = world.add_component(sun, TransformComponent)
    sun_t.rotation = Vec3f(-45.0, 35.0, 0.0)
    sun_light = world.add_component(sun, LightComponent)
    sun_light.type = LightType.DIRECTIONAL
    sun_light.color = COLOR_WHITE
    sun_light.intensity = 1.2


def _align_rod(
    world: World,
    rod_entity: Entity,
    p1: Vec3f,
    p2: Vec3f,
    thickness: float = 0.06,
) -> None:
    """Position and orient a cube mesh to visually connect two 2D (XY) points."""
    dx = p2.x - p1.x
    dy = p2.y - p1.y
    length = math.hypot(dx, dy)
    angle_deg = math.degrees(math.atan2(dy, dx))

    t = world.get_component(rod_entity, TransformComponent)
    t.position = Vec3f((p1.x + p2.x) * 0.5, (p1.y + p2.y) * 0.5, (p1.z + p2.z) * 0.5)
    t.rotation = Vec3f(0.0, 0.0, angle_deg)
    t.scale = Vec3f(max(length, 1e-3), thickness, thickness)


@dataclass
class SceneState:
    scene_id: int = 1
    # Scene 1 (double pendulum)
    pendulum_anchor: Entity | None = None
    pendulum_bob1: Entity | None = None
    pendulum_bob2: Entity | None = None
    pendulum_rod1: Entity | None = None
    pendulum_rod2: Entity | None = None
    # Scene 2 (net)
    net_nodes: list[Entity] = field(default_factory=list)
    net_balls: list[Entity] = field(default_factory=list)
    # Scene 3 (wrecking ball)
    wreck_anchor: Entity | None = None
    wreck_ball: Entity | None = None
    wreck_rod: Entity | None = None


def build_double_pendulum_scene(world: World, physics: PhysicsSystem) -> SceneState:
    """Scene 1: 2D chaotic double pendulum locked to the XY plane."""
    state = SceneState(scene_id=1)
    physics.set_gravity(Vec3f(0.0, -9.81, 0.0))
    _setup_lighting_and_camera(world, cam_pos=Vec3f(0.0, 0.5, 13.0))

    anchor_pos = Vec3f(0.0, 3.2, 0.0)
    l1 = 2.4
    l2 = 2.4

    # Start near horizontal with a slight offset so motion is energetic and chaotic
    theta1 = math.radians(105.0)  # measured from -Y axis
    theta2 = math.radians(135.0)
    bob1_pos = Vec3f(
        anchor_pos.x + l1 * math.sin(theta1),
        anchor_pos.y - l1 * math.cos(theta1),
        0.0,
    )
    bob2_pos = Vec3f(
        bob1_pos.x + l2 * math.sin(theta2),
        bob1_pos.y - l2 * math.cos(theta2),
        0.0,
    )

    # Static pivot
    anchor = _spawn_mesh_entity(
        world, PrimitiveType.SPHERE, anchor_pos, Vec3f(0.18, 0.18, 0.18), COLOR_WHITE
    )
    rb_a = world.add_component(anchor, RigidbodyComponent)
    rb_a.is_static = True
    col_a = world.add_component(anchor, ColliderComponent)
    col_a.type = ColliderType.SPHERE
    col_a.radius = 1.0

    # Upper bob
    bob1 = _spawn_mesh_entity(
        world, PrimitiveType.SPHERE, bob1_pos, Vec3f(0.35, 0.35, 0.35), COLOR_CYAN
    )
    rb1 = world.add_component(bob1, RigidbodyComponent)
    rb1.mass = 1.2
    rb1.linear_damping = 0.002
    rb1.angular_damping = 0.002
    rb1.allow_sleeping = False
    rb1.lock_position_z = True
    rb1.lock_rotation_x = True
    rb1.lock_rotation_y = True
    col1 = world.add_component(bob1, ColliderComponent)
    col1.type = ColliderType.SPHERE
    col1.radius = 1.0

    # Lower bob
    bob2 = _spawn_mesh_entity(
        world, PrimitiveType.SPHERE, bob2_pos, Vec3f(0.35, 0.35, 0.35), COLOR_ORANGE
    )
    rb2 = world.add_component(bob2, RigidbodyComponent)
    rb2.mass = 1.0
    rb2.linear_damping = 0.002
    rb2.angular_damping = 0.002
    rb2.allow_sleeping = False
    rb2.lock_position_z = True
    rb2.lock_rotation_x = True
    rb2.lock_rotation_y = True
    col2 = world.add_component(bob2, ColliderComponent)
    col2.type = ColliderType.SPHERE
    col2.radius = 1.0

    # Rigid distance constraints for both arms
    c1 = DistanceConstraintDesc()
    c1.entity_a = anchor
    c1.entity_b = bob1
    c1.point_a = anchor_pos
    c1.point_b = bob1_pos
    c1.min_distance = l1
    c1.max_distance = l1
    physics.add_distance_constraint(world, c1)

    c2 = DistanceConstraintDesc()
    c2.entity_a = bob1
    c2.entity_b = bob2
    c2.point_a = bob1_pos
    c2.point_b = bob2_pos
    c2.min_distance = l2
    c2.max_distance = l2
    physics.add_distance_constraint(world, c2)

    # Visual rods (non-colliding meshes updated each frame)
    rod1 = _spawn_mesh_entity(
        world, PrimitiveType.CUBE, anchor_pos, Vec3f(l1, 0.06, 0.06), COLOR_GRAY
    )
    rod2 = _spawn_mesh_entity(
        world, PrimitiveType.CUBE, bob1_pos, Vec3f(l2, 0.06, 0.06), COLOR_YELLOW
    )
    _align_rod(world, rod1, anchor_pos, bob1_pos)
    _align_rod(world, rod2, bob1_pos, bob2_pos)

    state.pendulum_anchor = anchor
    state.pendulum_bob1 = bob1
    state.pendulum_bob2 = bob2
    state.pendulum_rod1 = rod1
    state.pendulum_rod2 = rod2
    return state


def _drop_net_ball(world: World, state: SceneState, x: float = 0.0, z: float = 0.0) -> None:
    ball = _spawn_mesh_entity(
        world, PrimitiveType.SPHERE, Vec3f(x, 4.5, z), Vec3f(0.65, 0.65, 0.65), COLOR_RED
    )
    rb = world.add_component(ball, RigidbodyComponent)
    rb.mass = 4.0
    rb.restitution = 0.35
    rb.friction = 0.4
    rb.allow_sleeping = False
    col = world.add_component(ball, ColliderComponent)
    col.type = ColliderType.SPHERE
    col.radius = 1.0
    state.net_balls.append(ball)


def build_net_scene(world: World, physics: PhysicsSystem) -> SceneState:
    """Scene 2: Elastic 3D net suspended by its four corners catching a heavy ball."""
    state = SceneState(scene_id=2)
    physics.set_gravity(Vec3f(0.0, -9.81, 0.0))
    _setup_lighting_and_camera(
        world,
        cam_pos=Vec3f(0.0, 5.5, 11.5),
        cam_rot=Vec3f(-24.0, 0.0, 0.0),
    )

    cols = 9
    rows = 9
    spacing = 0.85
    start_x = -0.5 * (cols - 1) * spacing
    start_z = -0.5 * (rows - 1) * spacing
    net_y = 0.5

    grid: list[list[Entity]] = []
    positions: list[list[Vec3f]] = []

    for r in range(rows):
        row_entities: list[Entity] = []
        row_positions: list[Vec3f] = []
        for c in range(cols):
            pos = Vec3f(start_x + c * spacing, net_y, start_z + r * spacing)
            is_corner = (r in (0, rows - 1)) and (c in (0, cols - 1))
            color = COLOR_YELLOW if is_corner else COLOR_CYAN
            radius = 0.16 if is_corner else 0.13

            node = _spawn_mesh_entity(
                world,
                PrimitiveType.SPHERE,
                pos,
                Vec3f(radius, radius, radius),
                color,
            )
            rb = world.add_component(node, RigidbodyComponent)
            rb.is_static = is_corner
            rb.mass = 0.25
            rb.linear_damping = 0.25
            rb.angular_damping = 0.25
            rb.restitution = 0.1
            rb.friction = 0.6
            rb.allow_sleeping = False

            col = world.add_component(node, ColliderComponent)
            col.type = ColliderType.SPHERE
            col.radius = 1.8  # slightly larger than visual sphere so balls don't slip through

            row_entities.append(node)
            row_positions.append(pos)
            state.net_nodes.append(node)
        grid.append(row_entities)
        positions.append(row_positions)

    def link(r1: int, c1: int, r2: int, c2: int, freq: float, damp: float) -> None:
        p1 = positions[r1][c1]
        p2 = positions[r2][c2]
        rest_len = math.dist((p1.x, p1.y, p1.z), (p2.x, p2.y, p2.z))
        d = DistanceConstraintDesc()
        d.entity_a = grid[r1][c1]
        d.entity_b = grid[r2][c2]
        d.point_a = p1
        d.point_b = p2
        d.min_distance = 0.0
        d.max_distance = rest_len
        d.spring_frequency = freq
        d.spring_damping = damp
        physics.add_distance_constraint(world, d)

    # Structural + diagonal shear springs
    for r in range(rows):
        for c in range(cols):
            if c + 1 < cols:
                link(r, c, r, c + 1, freq=7.5, damp=0.35)
            if r + 1 < rows:
                link(r, c, r + 1, c, freq=7.5, damp=0.35)
            if r + 1 < rows and c + 1 < cols:
                link(r, c, r + 1, c + 1, freq=5.0, damp=0.35)
            if r + 1 < rows and c - 1 >= 0:
                link(r, c, r + 1, c - 1, freq=5.0, damp=0.35)

    # Drop an initial heavy ball into the center of the net
    _drop_net_ball(world, state, x=0.0, z=0.0)
    return state


def build_wrecking_ball_scene(world: World, physics: PhysicsSystem) -> SceneState:
    """Scene 3: Swinging wrecking ball smashing into a stack of cubes."""
    state = SceneState(scene_id=3)
    physics.set_gravity(Vec3f(0.0, -9.81, 0.0))
    _setup_lighting_and_camera(
        world,
        cam_pos=Vec3f(0.5, 4.0, 14.5),
        cam_rot=Vec3f(-10.0, 0.0, 0.0),
    )

    # Ground plane
    floor = _spawn_mesh_entity(
        world, PrimitiveType.PLANE, Vec3f(0.0, 0.0, 0.0), Vec3f(25.0, 1.0, 25.0), COLOR_GRAY
    )
    floor_col = world.add_component(floor, ColliderComponent)
    floor_col.type = ColliderType.PLANE
    floor_col.plane_normal = Vec3f(0.0, 1.0, 0.0)
    floor_col.plane_distance = 0.0

    # Cube tower on the right
    colors = [COLOR_BLUE, COLOR_GREEN, COLOR_YELLOW, COLOR_ORANGE]
    cube_size = 0.9
    for row in range(4):
        for col_idx in range(3):
            x = 1.6 + col_idx * (cube_size + 0.04)
            y = 0.5 * cube_size + row * (cube_size + 0.01)
            cube = _spawn_mesh_entity(
                world,
                PrimitiveType.CUBE,
                Vec3f(x, y, 0.0),
                Vec3f(cube_size, cube_size, cube_size),
                colors[(row + col_idx) % len(colors)],
            )
            rb = world.add_component(cube, RigidbodyComponent)
            rb.mass = 1.0
            rb.friction = 0.6
            rb.restitution = 0.2
            col = world.add_component(cube, ColliderComponent)
            col.type = ColliderType.BOX
            col.half_extents = Vec3f(0.5, 0.5, 0.5)

    # Wrecking ball pendulum on the left
    anchor_pos = Vec3f(0.2, 6.2, 0.0)
    ball_pos = Vec3f(-4.3, 5.2, 0.0)
    rope_len = math.dist(
        (anchor_pos.x, anchor_pos.y, anchor_pos.z),
        (ball_pos.x, ball_pos.y, ball_pos.z),
    )

    anchor = _spawn_mesh_entity(
        world, PrimitiveType.SPHERE, anchor_pos, Vec3f(0.2, 0.2, 0.2), COLOR_WHITE
    )
    world.add_component(anchor, RigidbodyComponent).is_static = True
    col_a = world.add_component(anchor, ColliderComponent)
    col_a.type = ColliderType.SPHERE
    col_a.radius = 1.0

    ball = _spawn_mesh_entity(
        world, PrimitiveType.SPHERE, ball_pos, Vec3f(0.75, 0.75, 0.75), COLOR_RED
    )
    rb_ball = world.add_component(ball, RigidbodyComponent)
    rb_ball.mass = 12.0
    rb_ball.restitution = 0.4
    rb_ball.allow_sleeping = False
    col_b = world.add_component(ball, ColliderComponent)
    col_b.type = ColliderType.SPHERE
    col_b.radius = 1.0

    rope = DistanceConstraintDesc()
    rope.entity_a = anchor
    rope.entity_b = ball
    rope.point_a = anchor_pos
    rope.point_b = ball_pos
    rope.min_distance = 0.0
    rope.max_distance = rope_len
    physics.add_distance_constraint(world, rope)

    rod = _spawn_mesh_entity(
        world, PrimitiveType.CUBE, anchor_pos, Vec3f(rope_len, 0.06, 0.06), COLOR_GRAY
    )
    _align_rod(world, rod, anchor_pos, ball_pos)

    state.wreck_anchor = anchor
    state.wreck_ball = ball
    state.wreck_rod = rod
    return state


SCENE_BUILDERS = {
    1: ("2D Double Pendulum", build_double_pendulum_scene),
    2: ("Elastic Net Simulation", build_net_scene),
    3: ("Wrecking Ball & Cube Tower", build_wrecking_ball_scene),
}


def load_scene(world: World, physics: PhysicsSystem, scene_id: int) -> SceneState:
    physics.clear_constraints()
    world.clear()
    physics.on_init(world)
    name, builder = SCENE_BUILDERS[scene_id]
    print(f"[Scene {scene_id}] {name}")
    return builder(world, physics)


def update_visuals(world: World, state: SceneState) -> None:
    if state.scene_id == 1:
        assert (
            state.pendulum_anchor is not None
            and state.pendulum_bob1 is not None
            and state.pendulum_bob2 is not None
            and state.pendulum_rod1 is not None
            and state.pendulum_rod2 is not None
        )
        p0 = world.get_component(state.pendulum_anchor, TransformComponent).position
        p1 = world.get_component(state.pendulum_bob1, TransformComponent).position
        p2 = world.get_component(state.pendulum_bob2, TransformComponent).position
        _align_rod(world, state.pendulum_rod1, p0, p1)
        _align_rod(world, state.pendulum_rod2, p1, p2)
    elif state.scene_id == 3:
        assert (
            state.wreck_anchor is not None
            and state.wreck_ball is not None
            and state.wreck_rod is not None
        )
        p0 = world.get_component(state.wreck_anchor, TransformComponent).position
        p1 = world.get_component(state.wreck_ball, TransformComponent).position
        _align_rod(world, state.wreck_rod, p0, p1)


def trigger_scene_action(world: World, state: SceneState) -> None:
    if state.scene_id == 1 and state.pendulum_bob2 is not None:
        rb2 = world.get_component(state.pendulum_bob2, RigidbodyComponent)
        rb2.add_impulse(Vec3f(4.0, 2.0, 0.0))
    elif state.scene_id == 2:
        offset = ((len(state.net_balls) % 3) - 1) * 0.7
        _drop_net_ball(world, state, x=offset, z=0.0)
    elif state.scene_id == 3 and state.wreck_ball is not None:
        rb = world.get_component(state.wreck_ball, RigidbodyComponent)
        rb.add_impulse(Vec3f(40.0, 0.0, 0.0))


def run_headless_smoke_test() -> None:
    world = World()
    physics = PhysicsSystem()
    world.add_system(physics)

    # Test all 3 scenes for 1 second each
    for scene_id in (1, 2, 3):
        state = load_scene(world, physics, scene_id)
        for _ in range(60):
            world.update(1.0 / 60.0)
            update_visuals(world, state)

        if scene_id == 1:
            assert state.pendulum_bob2 is not None
            pos = world.get_component(state.pendulum_bob2, TransformComponent).position
            assert abs(pos.z) < 0.05, f"Double pendulum drifted out of 2D XY plane: z={pos.z}"
        elif scene_id == 2:
            ball = state.net_balls[0]
            pos = world.get_component(ball, TransformComponent).position
            assert pos.y > -3.0, f"Ball fell straight through net: y={pos.y}"
        elif scene_id == 3:
            assert state.wreck_ball is not None
            pos = world.get_component(state.wreck_ball, TransformComponent).position
            assert pos.x > -4.0, f"Wrecking ball did not swing forward: x={pos.x}"

    world.cleanup()
    world.clear()
    print("Headless smoke test passed for all 3 scenes!")


def main() -> None:
    if "--headless" in sys.argv:
        run_headless_smoke_test()
        return

    gpu = GpuContext()
    world = World()
    window = Window(gpu, Vec2u(1280, 720), "glsim Physics Demos [1: Pendulum | 2: Net | 3: Wrecking Ball]")
    world.add_system(RenderingSystem(gpu, window))

    physics = PhysicsSystem(gpu)
    world.add_system(physics)

    pending_scene: list[int] = []
    pending_action: list[bool] = []
    should_quit = False

    def on_key_press(event: KeyPressEvent) -> None:
        nonlocal should_quit
        if event.key_code == KeyCode.N1:
            pending_scene.append(1)
        elif event.key_code == KeyCode.N2:
            pending_scene.append(2)
        elif event.key_code == KeyCode.N3:
            pending_scene.append(3)
        elif event.key_code == KeyCode.R:
            pending_scene.append(-1)  # reload current
        elif event.key_code == KeyCode.SPACE:
            pending_action.append(True)
        elif event.key_code == KeyCode.ESCAPE:
            should_quit = True

    subscribe_event(EventType.KEY_PRESS, on_key_press)

    state = load_scene(world, physics, 1)

    last = time.perf_counter()
    while not window.should_close() and not should_quit:
        now = time.perf_counter()
        dt = min(now - last, 0.05)
        last = now

        window.poll_events()

        if pending_scene:
            req = pending_scene.pop()
            pending_scene.clear()
            target = state.scene_id if req == -1 else req
            state = load_scene(world, physics, target)

        if pending_action:
            pending_action.clear()
            trigger_scene_action(world, state)

        world.update(dt)
        update_visuals(world, state)

    world.cleanup()
    world.clear()


if __name__ == "__main__":
    main()
