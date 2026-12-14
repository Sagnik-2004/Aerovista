#pragma once
#include "effects/Smoke.hpp"
#include "world/TimeOfDay.hpp"
#include <cstdint>
#include <string>
namespace av {
struct WeatherSettings {
    glm::vec3 wind{0};
    float gusts=0, turbulence=0, clouds=0, rain=0;
    std::uint32_t seed=47;
    static WeatherSettings preset(const std::string& name);
};
struct WeatherSample {
    glm::vec3 wind{0}, angularAcceleration{0};
};
WeatherSample sampleWeather(const WeatherSettings& settings,double seconds,glm::vec3 position);
EnvironmentState weatherEnvironment(EnvironmentState environment,const WeatherSettings& settings);
class SurfaceWorld;
struct RainView {
    glm::vec3 cameraVelocity{0};const SurfaceWorld* world=nullptr;
    const Transform* aircraft=nullptr;bool transport=false,splashes=true;
};
void appendRain(const WeatherSettings& settings,double seconds,glm::vec3 eye,glm::vec3 wind,glm::vec3 drift,
                int gridSide,std::vector<SmokeSprite>& sprites,const RainView& view={});
}
