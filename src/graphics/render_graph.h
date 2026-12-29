#pragma once

#include "gpukit/device.h"
#include "gpukit/types.h"
#include "graphics/render_pass.h"

namespace glsim {

typedef size_t VImageHandle;

struct RenderPassImageDef {
	gpukit::DataFormat format = gpukit::DataFormat::UNDEFINED;
	gpukit::Vec2u size = gpukit::Vec2u::zero();
};

class RenderGraph {
public:
	RenderGraph();
	~RenderGraph();

	template <typename T, typename... Args>
		requires std::is_base_of_v<IRenderPass, T>
	void add_pass(Args&&... args) {
		auto pass = std::make_unique<T>(std::forward<Args>(args)...);
		_passes.push_back({ std::move(pass) });
	}

	/**
	 * Creates or retrieves virtual image
	 * NOTE: def must be defined if resource does not exist
	 */
	VImageHandle declare_image(const std::string& name, RenderPassImageDef def = {});

	VImageHandle import_image(const std::string& name, gpukit::Image physical_handle);

	void set_render_target(VImageHandle handle);
	void set_sampled(VImageHandle handle);
	void set_storage_write(VImageHandle handle);

	void compile(const gpukit::Vec2u& size);
	void execute(gpukit::CommandBuffer cmd, const RenderQueue& queue);

	gpukit::Image get_image(VImageHandle handle) const;

	bool transition_image(
			gpukit::CommandBuffer cmd, VImageHandle handle, gpukit::ImageLayout new_layout);

private:
	size_t _get_or_create_resource_handle(const std::string& name);

private:
	struct ResourceNode {
		std::string name;

		gpukit::DataFormat format = gpukit::DataFormat::UNDEFINED;
		gpukit::Vec2u size = gpukit::Vec2u::zero();
		gpukit::Image image_handle = GL_NULL_HANDLE;
		gpukit::ImageLayout current_layout = gpukit::ImageLayout::UNDEFINED;
		gpukit::ImageUsageFlags current_usage = 0;

		bool is_external = false;
	};

	struct RenderPassImageUsage {
		gpukit::ImageUsageFlags usage;
		gpukit::ImageLayout layout;
	};

	struct PassNode {
		std::unique_ptr<IRenderPass> pass;
		std::unordered_map<VImageHandle, RenderPassImageUsage> image_infos;
	};

	std::vector<ResourceNode> _resources;
	std::vector<PassNode> _passes;

	PassNode* _current_setup_pass = nullptr;
	gpukit::Vec2u _last_size = gpukit::Vec2u::zero();
};

} //namespace glsim
