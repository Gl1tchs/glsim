#include "graphics/render_graph.h"

#include "core/log.h"
#include "gpukit/types.h"
#include "graphics/render_pass.h"

namespace glsim {

RenderGraph::RenderGraph() {
	// Reserve index 0 as invalid so handles starting at 1 are valid indices
	_resources.emplace_back();
}

RenderGraph::~RenderGraph() {
	for (auto& node : _resources) {
		if (node.is_external || node.image_handle == GL_NULL_HANDLE) {
			continue;
		}

		gpukit::image_free(node.image_handle);
		node.image_handle = GL_NULL_HANDLE;
	}
}

VImageHandle RenderGraph::declare_image(const std::string& name, RenderPassImageDef def) {
	size_t handle = _get_or_create_resource_handle(name);

	ResourceNode& node = _resources[handle];

	// Resource was already declared by another pass
	if (node.format != gpukit::DataFormat::UNDEFINED || node.is_external) {
		return handle;
	}

	node.format = def.format;
	node.size = def.size;

	return handle;
}

VImageHandle RenderGraph::import_image(const std::string& name, gpukit::Image physical_handle) {
	size_t handle = _get_or_create_resource_handle(name);

	ResourceNode& node = _resources[handle];
	node.format = gpukit::image_get_format(physical_handle).value();
	node.size = gpukit::image_get_size(physical_handle).value();
	node.current_usage = gpukit::image_get_image_usage(physical_handle).value();
	node.image_handle = physical_handle;
	node.current_layout = gpukit::ImageLayout::UNDEFINED;
	node.is_external = true;

	return handle;
}

void RenderGraph::set_render_target(VImageHandle handle) {
	if (!_current_setup_pass || handle >= _resources.size()) {
		return;
	}

	const ResourceNode& node = _resources[handle];

	auto& info = _current_setup_pass->image_infos[handle];
	info.usage = gpukit::IMAGE_USAGE_TRANSFER_SRC_BIT;
	if (gpukit::is_depth_format(node.format)) {
		info.usage |= gpukit::IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
		info.layout = gpukit::ImageLayout::DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
	} else {
		info.usage |= gpukit::IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
		info.layout = gpukit::ImageLayout::COLOR_ATTACHMENT_OPTIMAL;
	}
}

void RenderGraph::set_sampled(VImageHandle handle) {
	if (!_current_setup_pass || handle >= _resources.size()) {
		return;
	}

	const ResourceNode& node = _resources[handle];

	auto& info = _current_setup_pass->image_infos[handle];
	info.usage = gpukit::IMAGE_USAGE_SAMPLED_BIT;
	if (gpukit::is_depth_format(node.format)) {
		info.layout = gpukit::ImageLayout::DEPTH_STENCIL_READ_ONLY_OPTIMAL;
	} else {
		info.layout = gpukit::ImageLayout::SHADER_READ_ONLY_OPTIMAL;
	}
}

void RenderGraph::set_storage_write(VImageHandle handle) {
	if (!_current_setup_pass || handle >= _resources.size()) {
		return;
	}

	auto& info = _current_setup_pass->image_infos[handle];
	info.layout = gpukit::ImageLayout::GENERAL;
	info.usage = gpukit::IMAGE_USAGE_STORAGE_BIT | gpukit::IMAGE_USAGE_SAMPLED_BIT;
}

void RenderGraph::compile(const gpukit::Vec2u& size) {
	const bool target_resized = (size.x != _last_size.x || size.y != _last_size.y);
	_last_size = size;

	// Setup phase
	for (auto& pass_node : _passes) {
		pass_node.image_infos.clear();
		_current_setup_pass = &pass_node;
		pass_node.pass->setup(*this);
		_current_setup_pass = nullptr;
	}

	// Accumulate usage flags
	std::unordered_map<size_t, gpukit::ImageUsageFlags> global_usage;
	for (const auto& pass_node : _passes) {
		for (const auto& [handle, info] : pass_node.image_infos) {
			global_usage[handle] |= info.usage;
		}
	}

	// Lazy resource phase
	for (size_t i = 1; i < _resources.size(); ++i) { // skip index 0
		ResourceNode& node = _resources[i];

		if (node.is_external) {
			continue;
		}

		// info.size == 0: screen relative, else fixed
		gpukit::Vec2u intended_size = (node.size == gpukit::Vec2u::zero()) ? size : node.size;
		gpukit::ImageUsageFlags needed_usage = global_usage[i];

		// Check for resize or usage change
		bool needs_recreate = false;

		if (node.image_handle != GL_NULL_HANDLE) {
			// size changed
			if (target_resized && node.size == gpukit::Vec2u::zero()) {
				needs_recreate = true;
			}
			// usage changed
			if (node.current_usage != needed_usage) {
				needs_recreate = true;
			}
		}

		if (needs_recreate && node.image_handle != GL_NULL_HANDLE) {
			gpukit::image_free(node.image_handle);
			node.image_handle = GL_NULL_HANDLE;
			node.current_layout = gpukit::ImageLayout::UNDEFINED;
		}

		// Check if we need to create
		if (node.image_handle != GL_NULL_HANDLE) {
			continue;
		}

		// Check if this resource is actually used this frame
		if (needed_usage == 0) {
			continue; // not used this frame
		}

		gpukit::ImageCreateInfo create_info = {};
		create_info.format = node.format;
		create_info.size = intended_size;
		create_info.usage = needed_usage;
		create_info.mipmapped = false;
		create_info.samples = 1;

		const auto res = gpukit::image_create(create_info);
		if (res.is_ok()) {
			node.image_handle = res.value();
			node.current_usage = needed_usage;
			node.current_layout = gpukit::ImageLayout::UNDEFINED;
		} else {
			GL_LOG_ERROR("Failed to create RG image");
		}
	}

	if (target_resized) {
		// Invoke resize events on render passes
		for (const auto& pass_node : _passes) {
			pass_node.pass->on_resize(*this, size);
		}
	}
}

void RenderGraph::execute(gpukit::CommandBuffer cmd, const RenderQueue& queue) {
	for (const auto& pass_node : _passes) {
		// Pipeline barriers
		for (const auto& [handle, info] : pass_node.image_infos) {
			transition_image(cmd, handle, info.layout);
		}

		// Execute render pass
		pass_node.pass->execute(cmd, *this, queue);
	}
}

gpukit::Image RenderGraph::get_image(VImageHandle handle) const {
	if (handle == 0 || handle >= _resources.size()) {
		return GL_NULL_HANDLE;
	}
	return _resources[handle].image_handle;
}

bool RenderGraph::transition_image(
		gpukit::CommandBuffer cmd, VImageHandle handle, gpukit::ImageLayout new_layout) {
	if (handle == 0 || handle >= _resources.size()) {
		return false;
	}

	ResourceNode& node = _resources[handle];
	if (node.image_handle == GL_NULL_HANDLE) {
		return false;
	}

	const gpukit::Res<> result = gpukit::command_transition_image(
			cmd, node.image_handle, node.current_layout, new_layout);
	if (result.is_ok()) {
		node.current_layout = new_layout;
	}

	return (bool)result;
}

size_t RenderGraph::_get_or_create_resource_handle(const std::string& name) {
	// linear search and skip index 0
	for (size_t i = 1; i < _resources.size(); ++i) {
		if (_resources[i].name == name) {
			return i;
		}
	}

	// Create new
	ResourceNode node = {};
	node.name = name;
	node.format = gpukit::DataFormat::UNDEFINED;
	_resources.push_back(node);

	return _resources.size() - 1;
}

} //namespace glsim
