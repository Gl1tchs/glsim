#pragma once

#include "core/components.h"
#include "core/event_system.h"
#include "core/gpu_context.h"
#include "core/system.h"
#include "gpukit/device.h"
#include "gpukit/matrix.h"
#include "gpukit/types.h"
#include "graphics/render_graph.h"
#include "graphics/render_pass.h"
#include "graphics/renderer.h"
#include "graphics/window.h"

namespace glsim {

constexpr size_t MAX_INSTANCES = 1000;

class RenderingSystem : public System {
public:
	RenderingSystem(GpuContext& ctx, std::shared_ptr<Window> target);
	virtual ~RenderingSystem();

	void on_init(Registry& registry) override;
	void on_update(Registry& registry, float dt) override;
	void on_destroy(Registry& registry) override;

private:
	struct CameraData {
		gpukit::Mat4 view;
		gpukit::Mat4 proj;
		gpukit::Vec3f pos;
		Frustum frustum;
	};

	CameraData _get_main_camera_data(Registry& registry, float aspect_ratio);

	RenderQueue _extract_render_queue(
			Registry& registry, const Frustum& frustum, gpukit::Mat4 viewproj);

	std::shared_ptr<StaticMesh> _resolve_mesh(PrimitiveType type);

private:
	std::shared_ptr<Window> _window;
	std::unique_ptr<Renderer> _renderer;

	RenderGraph _render_graph;
	event::SubscriptionId _resize_sub_id = 0;

	std::shared_ptr<Texture> _white_texture;

	struct {
		std::shared_ptr<StaticMesh> cube;
		std::shared_ptr<StaticMesh> plane;
		std::shared_ptr<StaticMesh> sphere;
	} _primitives;
};

} //namespace glsim
