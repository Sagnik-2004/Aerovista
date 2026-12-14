#pragma once
#include "assets/ModelAsset.hpp"
#include "render/Geometry.hpp"
namespace av {
// Static, vertex-coloured distant stand geometry. Flyable rigs stay untouched.
Geometry parkedAircraftLOD(const ModelAsset&,float cell);
}
