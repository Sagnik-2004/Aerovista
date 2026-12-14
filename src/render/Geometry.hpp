#pragma once
#include <glm/glm.hpp>
#include <vector>
namespace av {
struct Vertex {glm::vec3 position,normal;glm::vec2 uv{0};glm::vec3 tint{1};};
struct Geometry {std::vector<Vertex> vertices;std::vector<unsigned int> indices;};
}
