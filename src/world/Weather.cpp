#include "world/Weather.hpp"
#include "world/Surface.hpp"
#include <cmath>
#include <algorithm>
#include <stdexcept>
namespace av {
namespace {
float hash(std::uint32_t value) {
    value^=value>>16;value*=0x7feb352du;value^=value>>15;value*=0x846ca68bu;value^=value>>16;
    return float(value>>8)/16777216.f;
}
float phase(std::uint32_t seed,int channel) {return hash(seed+std::uint32_t(channel)*747796405u)*6.2831853f;}
}
WeatherSettings WeatherSettings::preset(const std::string& name) {
    if(name=="calm")return {};
    if(name=="breezy")return {{3,0,-2},2,.45f,.40f,0,47};
    if(name=="rain")return {{5,0,-3},3,.65f,.82f,.75f,47};
    throw std::invalid_argument("Weather must be calm, breezy or rain");
}
WeatherSample sampleWeather(const WeatherSettings& s,double seconds,glm::vec3 position) {
    const float t=static_cast<float>(std::fmod(seconds,100000.));
    const float a=phase(s.seed,1),b=phase(s.seed,2),c=phase(s.seed,3);
    auto horizontal=glm::vec3(s.wind.x,0,s.wind.z);
    const auto direction=glm::length(horizontal)>.01f?glm::normalize(horizontal):glm::vec3(std::cos(a),0,std::sin(a));
    const float gust=s.gusts*(.6f*std::sin(t*.35f+a)+.4f*std::sin(t*.83f+b));
    const glm::vec3 eddy{
        .55f*std::sin(t*1.7f+position.x*.04f+a)+.45f*std::sin(t*3.1f+position.z*.055f+b),
        .55f*std::sin(t*2.2f+position.z*.04f+b)+.45f*std::cos(t*3.7f+position.x*.03f+c),
        .55f*std::cos(t*1.9f+position.x*.03f+c)+.45f*std::sin(t*2.9f+position.z*.04f+a)};
    WeatherSample result;
    result.wind=s.wind+direction*gust+eddy*s.turbulence*glm::vec3(.6f,.35f,.6f);
    const float speed=glm::length(result.wind);
    if(speed>150)result.wind*=150.f/speed;
    result.angularAcceleration=s.turbulence*.035f*glm::vec3(std::sin(t*2.7f+a),std::sin(t*1.9f+b),std::cos(t*3.3f+c));
    return result;
}
EnvironmentState weatherEnvironment(EnvironmentState e,const WeatherSettings& s) {
    const float cover=std::clamp(s.clouds,0.f,1.f);
    e.sunStrength*=1.f-.65f*cover;
    e.ambient*=1.f-.15f*cover;
    e.zenith=glm::mix(e.zenith,e.horizon*.72f,cover*.65f);
    if(e.hazeDensity>0)e.hazeDensity+=std::clamp(s.rain,0.f,1.f)*.00012f;
    e.horizon=glm::mix(e.horizon,e.horizon*.82f,std::clamp(s.rain,0.f,1.f)*.4f);
    return e;
}
void appendRain(const WeatherSettings& s,double seconds,glm::vec3 eye,glm::vec3 wind,glm::vec3 drift,
                int gridSide,std::vector<SmokeSprite>& sprites,const RainView& view) {
    if(s.rain<=0||gridSide<2)return;
    if(gridSide>64)throw std::invalid_argument("Rain grid budget exceeded");
    constexpr double height=40.;constexpr float spacing=1.6f;
    const int cx=static_cast<int>(std::floor((eye.x-drift.x)/spacing));
    const int cz=static_cast<int>(std::floor((eye.z-drift.z)/spacing));
    const double base=std::floor(eye.y/height)*height;
    const auto inverse=view.aircraft?glm::inverse(view.aircraft->matrix()):glm::mat4(1);
    const auto modulo=[](double x,double span){return x-std::floor(x/span)*span;};
    const auto sheltered=[&](glm::vec3 p){
        if(view.aircraft){const auto q=glm::vec3(inverse*glm::vec4(p,1));
            if(view.transport?std::abs(q.x)<1.9f&&q.y> -1.5f&&q.y<2.7f&&q.z> -19.5f&&q.z<19.5f:
                              std::abs(q.x)<.9f&&std::abs(q.y)<1.1f&&std::abs(q.z)<2.2f)return true;}
        return view.world&&view.world->obstacle(glm::dvec3(p),glm::dvec3(p+glm::vec3(0,45,0)),.01);
    };
    for(int z=0;z<gridSide;++z)for(int x=0;x<gridSide;++x)for(int layer=0;layer<2;++layer){
        const int ix=cx+x-gridSide/2,iz=cz+z-gridSide/2;
        const auto key=s.seed+std::uint32_t(ix)*374761393u+std::uint32_t(iz)*668265263u+std::uint32_t(layer)*2246822519u;
        const float speed=8.f+hash(key+3)*4.f;
        const double phase=modulo(hash(key+2)*height-seconds*speed,height);
        double y=base+phase;if(y<eye.y-height*.5)y+=height;if(y>eye.y+height*.5)y-=height;
        SmokeSprite drop;drop.kind=1;
        drop.position={(ix+hash(key))*spacing+drift.x,static_cast<float>(y),(iz+hash(key+1))*spacing+drift.z};
        const auto delta=glm::abs(drop.position-eye);
        const float edge=1-glm::smoothstep((gridSide*.5f-1.5f)*spacing,gridSide*.5f*spacing,std::max(delta.x,delta.z));
        const float vertical=1-glm::smoothstep(13.f,20.f,delta.y);
        drop.radius=.0025f+hash(key+4)*.003f;drop.opacity=s.rain*(.20f+hash(key+5)*.16f)*edge*vertical;
        const glm::vec3 fall(wind.x*.8f,-speed,wind.z*.8f);
        drop.streak=(fall-view.cameraVelocity)*(.018f+hash(key+6)*.010f);
        Surface floor;if(view.world)floor=view.world->sample(drop.position.x,drop.position.z);
        if(drop.opacity>.001f&&(!floor.valid||drop.position.y>floor.height+.06)&&!sheltered(drop.position))sprites.push_back(drop);
        if(!view.splashes||!floor.valid||floor.normal.y<.75||std::abs(eye.y-floor.height)>8||layer!=0)continue;
        const double period=height/speed;
        const float age=static_cast<float>(modulo(seconds-(base+hash(key+2)*height-floor.height)/speed,period));
        if(age>.32f||glm::length(glm::vec2(drop.position.x-eye.x,drop.position.z-eye.z))>24)continue;
        SmokeSprite splash;splash.kind=2;splash.position={drop.position.x,static_cast<float>(floor.height)+.025f,drop.position.z};
        if(sheltered(splash.position))continue;
        splash.radius=.04f+age*.60f;splash.opacity=s.rain*(1-age/.32f)*.32f*edge;splash.streak=glm::vec3(floor.normal);sprites.push_back(splash);
    }
}
}
