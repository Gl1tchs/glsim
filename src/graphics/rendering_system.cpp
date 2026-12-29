#include "graphics/rendering_system.h"

#include "core/registry.h"
#include "core/transform.h"
#include "gpukit/device.h"
#include "graphics/aabb.h"
#include "graphics/camera.h"
#include "graphics/passes/display_pass.h"
#include "graphics/passes/fxaa_pass.h"
#include "graphics/passes/geometry_pass.h"
#include "graphics/passes/lighting_pass.h"
#include "graphics/passes/overlay_pass.h"
#include "graphics/passes/ssao_pass.h"
#include "graphics/primitives.h"

namespace glsim {

RenderingSystem::RenderingSystem(GpuContext& ctx, std::shared_ptr<Window> window) :
		_window(std::move(window)),
		_renderer(std::make_unique<Renderer>(_window ? _window->get_swapchain_image_count() : 3)) {
	ctx.select();

	// Create primitives
	_primitives.cube = create_cube_mesh();
	_primitives.plane = create_plane_mesh();
	_primitives.sphere = create_sphere_mesh(16, 10);
	_primitives.arrow = create_arrow_mesh(12);

	_white_texture = Texture::create(gpukit::COLOR_WHITE);

	// Add render passes
	_render_graph.add_pass<GeometryPass>();
	_render_graph.add_pass<SSAOPass>();
	_render_graph.add_pass<LightingPass>();
	_render_graph.add_pass<OverlayPass>();
	_render_graph.add_pass<FXAAPass>();
	if (_window) {
		_render_graph.add_pass<DisplayPass>(_window->get_swapchain_format());
	}
}

RenderingSystem::~RenderingSystem() {
	if (_resize_sub_id != 0) {
		event::unsubscribe<WindowResizeEvent>(_resize_sub_id);
		_resize_sub_id = 0;
	}
	gpukit::device_wait();
}

void RenderingSystem::on_init(Registry& registry) {
	if (_window) {
		_resize_sub_id = event::subscribe<WindowResizeEvent>([this](const WindowResizeEvent& e) {
			_window->on_resize(e.size);
			_renderer->on_swapchain_resized(_window->get_swapchain_image_count());
		});
	}
}

void RenderingSystem::on_destroy(Registry& registry) {
	if (_resize_sub_id != 0) {
		event::unsubscribe<WindowResizeEvent>(_resize_sub_id);
		_resize_sub_id = 0;
	}
}

void RenderingSystem::on_update(Registry& registry, float dt) {
	if (!_window) {
		return;
	}

	// Minimized
	const gpukit::Vec2u size = _window->get_size();
	if (size.x == 0 || size.y == 0) {
		return;
	}

	_renderer->wait_for_frame();

	gpukit::Semaphore wait_sem = _renderer->get_wait_sem();

	uint32_t image_index = 0;
	gpukit::Image backbuffer = _window->get_target(wait_sem, &image_index);
	if (!backbuffer) {
		return;
	}

	// Resolve Camera
	const auto [cam_view, cam_proj, cam_pos, cam_frustum] = _get_main_camera_data(
			registry, static_cast<float>(size.x) / static_cast<float>(size.y));

	// Construct render queue
	RenderQueue queue = _extract_render_queue(registry, cam_frustum, cam_proj * cam_view);
	queue.camera_pos = cam_pos;
	queue.clear_color = _clear_color;
	queue.ambient_color = _ambient_color;

	// Compile and execute render graph
	VImageHandle backbuffer_handle = _render_graph.import_image("Backbuffer", backbuffer);

	_render_graph.compile(size);

	gpukit::CommandBuffer cmd = _renderer->begin_frame(backbuffer);
	{
		_render_graph.execute(cmd, queue);

		// Transition backbuffer for presentation
		_render_graph.transition_image(cmd, backbuffer_handle, gpukit::ImageLayout::PRESENT_SRC);
	}
	_renderer->end_frame(image_index);

	_window->present(_renderer->get_signal_sem(image_index));
}

RenderingSystem::CameraData RenderingSystem::_get_main_camera_data(
		Registry& registry, float aspect_ratio) {
	CameraData cam_data = {};
	for (Entity entity : registry.view<Transform, CameraComponent>()) {
		auto [transform, cc] = registry.get_many<Transform, CameraComponent>(entity);

		if (!cc->enabled) {
			continue;
		}

		cam_data.pos = transform->position;

		switch (cc->projection) {
			case CameraProjection::ORTHOGRAPHIC:
				cc->ortho.aspect_ratio = aspect_ratio;
				cam_data.proj = cc->ortho.get_projection_matrix();
				cam_data.view = cc->ortho.get_view_matrix(*transform);
				break;
			case CameraProjection::PERSPECTIVE:
				cc->persp.aspect_ratio = aspect_ratio;
				cam_data.proj = cc->persp.get_projection_matrix();
				cam_data.view = cc->persp.get_view_matrix(*transform);
				break;
		}

		break;
	}

	cam_data.frustum = Frustum::from_view_proj(cam_data.proj * cam_data.view);

	return cam_data;
}

RenderQueue RenderingSystem::_extract_render_queue(
		Registry& registry, const Frustum& frustum, gpukit::Mat4 viewproj) {
	RenderQueue queue;
	queue.viewproj = viewproj;
	queue.default_texture = _white_texture;

	// Temporary map to batch by Mesh
	std::unordered_map<std::shared_ptr<StaticMesh>, std::vector<QueueInstance>> batch_map;

	for (auto entity : registry.view<Transform, MeshComponent>()) {
		auto [transform, mesh_comp] = registry.get_many<Transform, MeshComponent>(entity);

		// Resolve Mesh
		std::shared_ptr<StaticMesh> mesh = _resolve_mesh(mesh_comp->type);
		if (!mesh) {
			continue;
		}

		// Culling
		const gpukit::Mat4 model = transform->to_mat4();
		if (!mesh->aabb.transform(model).is_inside_frustum(frustum)) {
			continue;
		}

		// Material Packing
		// We add the material to the linear list and get its index
		const uint32_t mat_index = static_cast<uint32_t>(queue.materials.size());

		{
			QueueMaterial q_mat = {};

			// Resolve material component if any
			if (MaterialComponent* mat_comp = registry.get<MaterialComponent>(entity)) {
				q_mat.base_color = mat_comp->base_color;

				// Resolve texture asset
				if (auto mat_texture = registry.get_asset_manager().get<Texture>(
							mat_comp->diffuse_tex_id)) {
					q_mat.albedo_map = mat_texture;
				}
			}

			if (!q_mat.albedo_map) {
				q_mat.albedo_map = _white_texture;
			}

			queue.materials.push_back(q_mat);
		}

		// Add Instance
		batch_map[mesh].push_back({ model, mat_index });
	}

	// Flatten Map to Vector
	for (auto& [mesh, instances] : batch_map) {
		queue.opaque_batches.push_back({ mesh, std::move(instances) });
	}

	// Extract engine-managed InstancedMeshComponent batches
	for (auto entity : registry.view<InstancedMeshComponent>()) {
		auto* inst = registry.get<InstancedMeshComponent>(entity);
		if (!inst || !inst->data || inst->data->count() == 0) {
			continue;
		}
		std::shared_ptr<StaticMesh> mesh = _resolve_mesh(inst->type);
		if (!mesh) {
			continue;
		}
		inst->data->sync_gpu();
		queue.gpu_batches.push_back({
				mesh,
				inst->data->instance_buffer_address(),
				inst->data->material_buffer_address(),
				inst->data->count(),
		});
	}

	// Extract FieldPlaneComponent overlays
	for (auto entity : registry.view<FieldPlaneComponent>()) {
		auto* fp = registry.get<FieldPlaneComponent>(entity);
		if (!fp || !fp->data || fp->data->empty()) {
			continue;
		}

		gpukit::Mat4 model(1.0f);
		if (Transform* t = registry.get<Transform>(entity)) {
			model = t->to_mat4();
		}

		model = model * gpukit::Mat4::scale(gpukit::Vec3f(fp->size.x, fp->size.y, 1.0f));

		QueueFieldPlane q_fp = {};
		q_fp.transform = model;
		q_fp.field_buffer_addr = fp->data->field_buffer_address();
		q_fp.overlay_buffer_addr = fp->data->overlay_buffer_address();
		q_fp.width = fp->data->width();
		q_fp.height = fp->data->height();
		q_fp.colormap = fp->colormap;
		q_fp.has_overlay = fp->data->has_overlay();
		q_fp.vmin = fp->vmin;
		q_fp.vmax = fp->vmax;
		q_fp.opacity = fp->opacity;
		q_fp.additive = fp->additive;
		q_fp.overlay_threshold = fp->overlay_threshold;
		q_fp.overlay_color = fp->overlay_color;
		queue.field_planes.push_back(q_fp);
	}

	// Extract LineBatchComponent overlays
	for (auto entity : registry.view<LineBatchComponent>()) {
		auto* lb = registry.get<LineBatchComponent>(entity);
		if (!lb || !lb->data || lb->data->empty()) {
			continue;
		}

		gpukit::Mat4 model(1.0f);
		if (Transform* t = registry.get<Transform>(entity)) {
			model = t->to_mat4();
		}

		QueueLineBatch q_lb = {};
		q_lb.transform = model;
		q_lb.vertex_buffer_addr = lb->data->vertex_buffer_address();
		q_lb.vertex_count = lb->data->vertex_count();
		q_lb.additive = lb->additive;
		queue.line_batches.push_back(q_lb);
	}

	// Extract active lights
	for (auto entity : registry.view<Transform, LightComponent>()) {
		auto [transform, light] = registry.get_many<Transform, LightComponent>(entity);
		if (!light->enabled) {
			continue;
		}

		QueueLight q_light = {};
		q_light.type = light->type;
		q_light.position = transform->position;
		// Shader expects L pointing from surface toward directional light source
		q_light.direction = -transform->get_forward();
		q_light.color = light->color;
		q_light.intensity = light->intensity;
		q_light.range = light->range;
		queue.lights.push_back(q_light);
	}

	return queue;
}

std::shared_ptr<StaticMesh> RenderingSystem::_resolve_mesh(PrimitiveType type) {
	switch (type) {
		case PrimitiveType::CUBE:
			return _primitives.cube;
		case PrimitiveType::PLANE:
			return _primitives.plane;
		case PrimitiveType::SPHERE:
			return _primitives.sphere;
		case PrimitiveType::ARROW:
			return _primitives.arrow;
		default:
			return nullptr;
	}
}

} //namespace glsim
