#pragma once

#include "graphics/mesh.h"

namespace glsim {

std::shared_ptr<StaticMesh> create_cube_mesh();

std::shared_ptr<StaticMesh> create_plane_mesh();

std::shared_ptr<StaticMesh> create_sphere_mesh(uint32_t sectors = 32, uint32_t stacks = 16);

std::shared_ptr<StaticMesh> create_arrow_mesh(uint32_t segments = 12);

} //namespace glsim
