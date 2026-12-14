#pragma once
#include "render/Geometry.hpp"
namespace av {
// Keep every outer edge sample so adjacent full/coarse chunks meet exactly.
Geometry terrainChunkLOD(const Geometry&,int width,int height,int step=4);
}
