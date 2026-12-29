#pragma once

#include "asset/asset_registry.h"
#include "gpukit/color.h"
#include "graphics/camera.h"
#include "graphics/instanced_mesh.h"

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

} //namespace glsim
