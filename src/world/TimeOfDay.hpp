#pragma once
#include <glm/glm.hpp>
#include <filesystem>
#include <string>
namespace av {
struct EnvironmentState {
    glm::vec3 sunDirection{0,1,0},sunColour{1},ambient{.2f},zenith{.1f,.3f,.5f},horizon{.5f,.6f,.7f};
    float sunStrength=1.6f,night=0,exposure=1.15f,hazeDensity=.00018f,fogFalloff=.006f,fogBase=0;
};
class TimeOfDay {
public:
    static TimeOfDay load(const std::filesystem::path& path);
    static double presetHour(const std::string& name);
    static double parseTime(const std::string& text);
    void advance(double dt);
    void setHour(double hour);
    double hour()const{return hour_;}
    std::string label()const;
    EnvironmentState evaluate()const;
    bool fogEnabled=true;
    bool cycling=false;
    double rate=60;
    float sunStrength=1.6f,exposureBias=1.f,hazeDensity=.00018f,fogFalloff=.006f,fogBase=0;
private:
    double hour_=14;
};
}
