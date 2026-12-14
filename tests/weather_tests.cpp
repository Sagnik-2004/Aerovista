#include "world/Weather.hpp"
#include "flight/FlightSimulation.hpp"
#include "render/Quality.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
namespace {
void check(bool value,const char* message) {if(!value)throw std::runtime_error(message);}
}
int main() {
    try {
        auto settings=av::WeatherSettings::preset("rain");
        settings.seed=1234;
        const auto original=av::sampleWeather(settings,12.5,{20,600,50});
        const auto replay=av::sampleWeather(settings,12.5,{20,600,50});
        check(original.wind==replay.wind && original.angularAcceleration==replay.angularAcceleration,"Weather seed replay differs");
        settings.seed++;
        check(av::sampleWeather(settings,12.5,{20,600,50}).wind!=original.wind,"Seed did not change the weather");
        settings.seed--;
        for(int tick=0;tick<2400;++tick) {
            const double t=tick/120.;
            const auto now=av::sampleWeather(settings,t,{20,600,50});
            const auto next=av::sampleWeather(settings,t+1./120.,{20,600,50});
            check(glm::length(now.wind-settings.wind)<settings.gusts+settings.turbulence+1e-4f,"Gust exceeded its envelope");
            check(glm::length(next.wind-now.wind)<.1f,"Discontinuous weather step");
        }
        const auto calm=av::WeatherSettings::preset("calm");
        check(av::sampleWeather(calm,30,{0,10,0}).wind==glm::vec3(0),"Calm weather is not calm");
        std::vector<av::SmokeSprite> rain,repeated;
        av::appendRain(settings,4,{0,5,0},{5,0,-3},{20,0,-12},16,rain);
        av::appendRain(settings,4,{0,5,0},{5,0,-3},{20,0,-12},16,repeated);
        check(!rain.empty()&&rain.size()<=512 && repeated.size()==rain.size(),"Rain exceeded its budget");
        for(std::size_t i=0;i<rain.size();++i)
            check(rain[i].position==repeated[i].position && rain[i].streak.y<0 && rain[i].opacity>0,
                  "Rain is not seeded/falling");
        settings.rain=0;rain.clear();
        av::appendRain(settings,4,{0,5,0},{5,0,-3},{20,0,-12},32,rain);
        check(rain.empty(),"Disabled rain emitted streaks");
        check(av::TimeOfDay::presetHour("morning")==8 && av::TimeOfDay::presetHour("night")==22,"Time preset mapping");
        for(const auto* level:{"low","medium","high"}) {
            av::Terrain terrain(av::Quality::terrainResolution(level),4096,1234);
            const auto& geometry=terrain.geometry();
            for(std::size_t i=0;i<geometry.indices.size();i+=117) {
                i-=i%3;
                const auto a=geometry.vertices[geometry.indices[i]].position;
                const auto b=geometry.vertices[geometry.indices[i+1]].position;
                const auto c=geometry.vertices[geometry.indices[i+2]].position;
                const auto p=(a+b+c)/3.f;
                check(std::abs(terrain.sample(p.x,p.z).height-p.y)<.002f,"Detail level collision differs from rendered triangle");
            }
        }
        av::FlightSimulation a,b;
        a.spawn("cruise");b.spawn("cruise");
        auto input=a.initialInputs();
        av::GroundControls controls;controls.gearDown=false;
        input.disturbanceMoment={100,0,0};
        a.step(1./120.,input,controls);
        input.disturbanceMoment={0,0,0};
        b.step(1./120.,input,controls);
        check(a.state().angularVelocity.x>b.state().angularVelocity.x,"Turbulence moment did not affect physics");
        std::cout<<"PASS: seeded weather replay, bounded continuous gusts, rain budgets, time presets, all terrain-query levels and turbulence moments\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
