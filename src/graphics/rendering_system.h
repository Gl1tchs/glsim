#pragma once

#include "core/components.h"
#include "core/event_system.h"
#include "core/gpu_context.h"
#include "core/system.h"
#include "gpukit/matrix.h"
#include "graphics/render_graph.h"
#include "graphics/render_pass.h"
#include "graphics/renderer.h"
#include "graphics/window.h"

namespace glsim {

constexpr size_t MAX_INSTANCES = 65536;
constexpr size_t MAX_BINDLESS_TEXTURES = 1000;

class RenderingSystem : public System {
public:
	RenderingSystem(GpuContext& ctx, std::shared_ptr<Window> target);
	virtual ~RenderingSystem();

	void on_init(Registry& registry) override;
	void on_update(Registry& registry, float dt) override;
	void on_destroy(Registry& registry) override;

	void set_clear_color(const gpukit::Color& p_color) { _clear_color = p_color; }
	const gpukit::Color& get_clear_color() const { return _clear_color; }

	void set_ambient_color(const gpukit::Color& p_color) { _ambient_color = p_color; }
	const gpukit::Color& get_ambient_color() const { return _ambient_color; }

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
	gpukit::Color _clear_color = gpukit::Color(0.52f, 0.8f, 0.92f);
	gpukit::Color _ambient_color = gpukit::Color(0.2f, 0.2f, 0.2f, 1.0f);

	struct {
		std::shared_ptr<StaticMesh> cube;
		std::shared_ptr<StaticMesh> plane;
		std::shared_ptr<StaticMesh> sphere;
		std::shared_ptr<StaticMesh> arrow;
	} _primitives;
};

} //namespace glsim
