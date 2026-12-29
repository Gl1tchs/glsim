#pragma once

#include "asset/asset_registry.h"
#include "gpukit/color.h"
#include "graphics/camera.h"
#include "graphics/field_data.h"
#include "graphics/instanced_mesh.h"
#include "graphics/line_batch.h"

namespace glsim {

// Rendering Components

enum class CameraProjection {
	ORTHOGRAPHIC,
	PERSPECTIVE,
};

struct CameraComponent {
	CameraProjection projection = CameraProjection::PERSPECTIVE;
	bool enabled = true;
	PerspectiveCamera persp = {};
	OrthographicCamera ortho = {};
};

enum class PrimitiveType : uint32_t {
	CUBE,
	PLANE,
	SPHERE,
	ARROW,
};

struct MeshComponent {
	PrimitiveType type = PrimitiveType::CUBE;
};

struct MaterialComponent {
	gpukit::Color base_color = gpukit::COLOR_WHITE;
	AssetHandle diffuse_tex_id = INVALID_ASSET_HANDLE;
};

enum class LightType : uint32_t {
	DIRECTIONAL = 0,
	POINT = 1,
};

struct LightComponent {
	LightType type = LightType::DIRECTIONAL;
	gpukit::Color color = gpukit::COLOR_WHITE;
	float intensity = 1.0f;
	float range = 25.0f;
	bool enabled = true;
};

struct InstancedMeshComponent {
	PrimitiveType type = PrimitiveType::SPHERE;
	std::shared_ptr<InstancedMeshData> data = std::make_shared<InstancedMeshData>();
};

struct FieldPlaneComponent {
	gpukit::Vec2f size = gpukit::Vec2f(10.0f, 10.0f);
	Colormap colormap = Colormap::RDBU;
	float vmin = -1.0f;
	float vmax = 1.0f;
	float opacity = 1.0f;
	bool additive = false;
	gpukit::Color overlay_color = gpukit::Color(1.0f, 1.0f, 1.0f, 0.35f);
	float overlay_threshold = 0.5f;
	std::shared_ptr<FieldData> data = std::make_shared<FieldData>();
};

struct LineBatchComponent {
	bool additive = false;
	std::shared_ptr<LineBatchData> data = std::make_shared<LineBatchData>();
};

} //namespace glsim
