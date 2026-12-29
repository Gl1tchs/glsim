#pragma once

#include "gpukit/device.h"
#include "gpukit/types.h"

namespace glsim {

enum class BlendMode : uint8_t {
	NONE = 0,
	ALPHA = 1,
	ADDITIVE = 2,
};

struct GraphicsPipelineCreateInfo {
	std::vector<gpukit::DataFormat> color_attachments;
	gpukit::DataFormat depth_attachment = gpukit::DataFormat::UNDEFINED;

	gpukit::RenderPrimitive primitive = gpukit::RenderPrimitive::TRIANGLE_LIST;

	bool enable_blend = false;
	BlendMode blend_mode = BlendMode::NONE;
	bool enable_depth_testing = true;
	bool enable_depth_write = true;

	bool wireframe = false;

	std::string vertex_shader;
	std::string fragment_shader;
};

struct GraphicsPipeline {
	gpukit::Pipeline pipeline = GL_NULL_HANDLE;
	gpukit::Shader shader = GL_NULL_HANDLE;

	~GraphicsPipeline();

	static std::shared_ptr<GraphicsPipeline> create(const GraphicsPipelineCreateInfo& info);
};

} //namespace glsim
