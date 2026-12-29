#pragma once

#include "gpukit/color.h"
#include "gpukit/device.h"
#include "gpukit/types.h"

namespace glsim {

struct TextureSamplerOptions {
	gpukit::ImageFiltering mag_filter = gpukit::ImageFiltering::LINEAR;
	gpukit::ImageFiltering min_filter = gpukit::ImageFiltering::LINEAR;
	gpukit::ImageWrappingMode wrap_u = gpukit::ImageWrappingMode::CLAMP_TO_EDGE;
	gpukit::ImageWrappingMode wrap_v = gpukit::ImageWrappingMode::CLAMP_TO_EDGE;
	gpukit::ImageWrappingMode wrap_w = gpukit::ImageWrappingMode::CLAMP_TO_EDGE;
};

/**
 * High level abstraction over Image handle. Provides functionality to load
 * image files as well as constructing from raw data.
 */
class Texture {
public:
	~Texture();

	static std::shared_ptr<Texture> create(const gpukit::Color& color,
			const gpukit::Vec2u& size = { 1, 1 }, TextureSamplerOptions sampler = {});

	static std::shared_ptr<Texture> create(gpukit::DataFormat format, const gpukit::Vec2u& size,
			const void* data = nullptr, TextureSamplerOptions sampler = {});

	static std::shared_ptr<Texture> load_from_file(
			const fs::path& asset_path, const TextureSamplerOptions& sampler = {});

	gpukit::ShaderUniform get_uniform(uint32_t binding) const;

	gpukit::DataFormat get_format() const;

	const gpukit::Vec2u& get_size() const;

	gpukit::Image get_image() const;

	gpukit::Sampler get_sampler() const;

private:
	gpukit::DataFormat _format = gpukit::DataFormat::UNDEFINED;
	gpukit::Image _image = GL_NULL_HANDLE;
	gpukit::Sampler _sampler = GL_NULL_HANDLE;
	gpukit::Vec2u _size = gpukit::Vec2u::zero();

	TextureSamplerOptions _sampler_options;
};

} //namespace glsim
