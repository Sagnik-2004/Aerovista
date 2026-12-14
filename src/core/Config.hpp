#pragma once
#include <filesystem>
#include <string>

namespace av {
struct Config {
    int width = 1920, height = 1080, msaa = 4;
    bool fxaa=true,adaptive=true;
    bool vsync = true, showPanel = true, wireframe = false;
    std::string quality="auto";
    float renderScale=0;
    double fixedHz = 120.0;
    int maxCatchupSteps = 8;
    static Config load(const std::filesystem::path& path);
};
}
