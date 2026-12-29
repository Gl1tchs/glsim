#include "graphics/texture.h"

#include "core/log.h"
#include "gpukit/types.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace glsim {

Texture::~Texture() {
	if (_image) {
		gpukit::image_free(_image);
	}
	if (_sampler) {
		gpukit::sampler_free(_sampler);
	}
}

std::shared_ptr<Texture> Texture::create(
		const gpukit::Color& color, const gpukit::Vec2u& size, TextureSamplerOptions sampler) {
	const uint32_t packed = color.as_uint();

	// Convert RRGGBBAA to RGBA byte order for R8G8B8A8_UNORM
	const std::array<uint8_t, 4> rgba = {
		static_cast<uint8_t>((packed >> 24) & 0xFF),
		static_cast<uint8_t>((packed >> 16) & 0xFF),
		static_cast<uint8_t>((packed >> 8) & 0xFF),
		static_cast<uint8_t>(packed & 0xFF),
	};

	const size_t pixel_count = static_cast<size_t>(size.x) * size.y;
	std::vector<uint8_t> pixels(pixel_count * 4);

	for (size_t i = 0; i < pixel_count; ++i) {
		std::ranges::copy(rgba, pixels.begin() + static_cast<std::ptrdiff_t>(i * 4));
	}

	return Texture::create(gpukit::DataFormat::R8G8B8A8_UNORM, size, pixels.data(), sampler);
}

std::shared_ptr<Texture> Texture::create(gpukit::DataFormat format, const gpukit::Vec2u& size,
		const void* data, TextureSamplerOptions sampler_opt) {
	gpukit::ImageCreateInfo image_info = {};
	image_info.format = format;
	image_info.size = size;
	image_info.data = data;
	image_info.mipmapped = true;

	gpukit::Image image = gpukit::image_create(image_info).value();

	gpukit::SamplerCreateInfo sampler_info = {};
	sampler_info.min_filter = sampler_opt.min_filter;
	sampler_info.mag_filter = sampler_opt.mag_filter;
	sampler_info.wrap_u = sampler_opt.wrap_u;
	sampler_info.wrap_v = sampler_opt.wrap_v;
	sampler_info.wrap_w = sampler_opt.wrap_w;
	sampler_info.mip_levels = gpukit::image_get_mip_levels(image).value();

	gpukit::Sampler sampler = gpukit::sampler_create(sampler_info).value();

	std::shared_ptr<Texture> tx = std::make_shared<Texture>();
	tx->_format = format;
	tx->_size = size;
	tx->_image = image;
	tx->_sampler = sampler;
	tx->_sampler_options = sampler_opt;

	return tx;
}

std::shared_ptr<Texture> Texture::load_from_file(
		const fs::path& path, const TextureSamplerOptions& sampler_opt) {
	if (!fs::exists(path)) {
		GL_LOG_ERROR(
				"[Texture::load_from_file] Unable to load texture from file, file does not exist.");
		return nullptr;
	}

	int w = 0;
	int h = 0;
	stbi_uc* data = stbi_load(path.string().c_str(), &w, &h, nullptr, STBI_rgb_alpha);
	if (!data) {
		GL_LOG_ERROR("[Texture::load_from_file] Failed to decode image: {}", path.string());
		return nullptr;
	}

	auto tx = Texture::create(gpukit::DataFormat::R8G8B8A8_UNORM,
			gpukit::Vec2u(static_cast<uint32_t>(w), static_cast<uint32_t>(h)), data, sampler_opt);

	stbi_image_free(data);

	return tx;
}

gpukit::ShaderUniform Texture::get_uniform(uint32_t binding) const {
	gpukit::ShaderUniform uniform;
	uniform.type = gpukit::ShaderUniformType::SAMPLER_WITH_TEXTURE;
	uniform.binding = binding;
	uniform.data.push_back(_sampler);
	uniform.data.push_back(_image);

	return uniform;
}

gpukit::DataFormat Texture::get_format() const { return _format; }

const gpukit::Vec2u& Texture::get_size() const { return _size; }

gpukit::Image Texture::get_image() const { return _image; }

gpukit::Sampler Texture::get_sampler() const { return _sampler; }

} //namespace glsim
