#include "world/TimeOfDay.hpp"
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include <set>
namespace av {
namespace {
float smooth(float a,float b,float x){float t=std::clamp((x-a)/(b-a),0.f,1.f);return t*t*(3-2*t);}
std::string trim(const std::string& s){auto a=s.find_first_not_of(" \t\r\n"),b=s.find_last_not_of(" \t\r\n");return a==std::string::npos?"":s.substr(a,b-a+1);}
double number(const std::string& s){std::size_t n=0;double value=std::stod(s,&n);if(n!=s.size()||!std::isfinite(value))throw std::invalid_argument("Invalid finite number");return value;}
}
double TimeOfDay::presetHour(const std::string& name) {
    if(name=="dawn")return 6.;
    if(name=="morning")return 8.;
    if(name=="noon")return 12.;
    if(name=="afternoon")return 15.;
    if(name=="evening")return 17.5;
    if(name=="night")return 22.;
    throw std::invalid_argument("Time preset must be dawn, morning, noon, afternoon, evening or night");
}
double TimeOfDay::parseTime(const std::string& text){
    auto colon=text.find(':');if(colon==std::string::npos){double h=number(text);if(h<0||h>=24)throw std::invalid_argument("Hour must be in [0,24)");return h;}
    const double h=number(text.substr(0,colon)),m=number(text.substr(colon+1));if(h<0||h>=24||m<0||m>=60||std::floor(h)!=h||std::floor(m)!=m)throw std::invalid_argument("Use HH:MM in 00:00..23:59");return h+m/60.;
}
void TimeOfDay::setHour(double hour){if(!std::isfinite(hour))throw std::invalid_argument("Non-finite clock");hour_=std::fmod(std::fmod(hour,24.)+24.,24.);}
void TimeOfDay::advance(double dt){if(!std::isfinite(dt)||dt<0)throw std::invalid_argument("Invalid clock delta");if(cycling)setHour(hour_+dt*rate/3600.);}
std::string TimeOfDay::label()const{int total=static_cast<int>(std::floor(hour_*60.+1e-6))%1440;std::ostringstream out;out<<std::setfill('0')<<std::setw(2)<<total/60<<':'<<std::setw(2)<<total%60;return out.str();}
EnvironmentState TimeOfDay::evaluate()const{
    EnvironmentState e;const float angle=static_cast<float>((hour_-6.)/24.*glm::two_pi<double>());
    e.sunDirection=glm::normalize(glm::vec3(std::cos(angle),std::sin(angle),-.35f*std::sin(angle)));
    const float elevation=e.sunDirection.y,day=smooth(-.12f,.18f,elevation),warm=1-smooth(.0f,.65f,elevation),twilight=(1-smooth(.0f,.42f,std::abs(elevation)))*day;
    e.night=1-day;e.sunStrength=sunStrength*smooth(0,.16f,elevation);
    e.sunColour=glm::mix(glm::vec3(1,.93f,.82f),glm::vec3(1,.38f,.13f),warm);
    e.ambient=glm::mix(glm::vec3(.013f,.02f,.038f),glm::vec3(.20f,.24f,.29f),day);
    e.zenith=glm::mix(glm::vec3(.001f,.002f,.008f),glm::vec3(.11f,.30f,.53f),day);
    e.horizon=glm::mix(glm::vec3(.006f,.012f,.027f),glm::vec3(.52f,.64f,.72f),day);
    e.horizon=glm::mix(e.horizon,glm::vec3(.65f,.22f,.09f),twilight*.75f);
    e.exposure=glm::mix(1.15f,1.8f,e.night)*exposureBias;e.hazeDensity=fogEnabled?hazeDensity:0; e.fogFalloff=fogFalloff; e.fogBase=fogBase;return e;
}
TimeOfDay TimeOfDay::load(const std::filesystem::path& path){
    std::ifstream in(path);if(!in)throw std::runtime_error("Cannot read time settings: "+path.string());
    TimeOfDay result;std::string line,section;int n=0;std::set<std::string> seen;
    while(std::getline(in,line)){
        ++n;line=trim(line.substr(0,line.find_first_of("#;")));if(line.empty())continue;
        if(line.front()=='['&&line.back()==']'){section=line.substr(1,line.size()-2);continue;}
        auto equals=line.find('=');if(equals==std::string::npos)throw std::runtime_error("Invalid time.ini line "+std::to_string(n));
        const auto key=section+'.'+trim(line.substr(0,equals)),value=trim(line.substr(equals+1));
        try{
            if(!seen.insert(key).second)throw std::invalid_argument("Duplicate setting");
            if(key=="clock.hour")result.setHour(parseTime(value));
            else if(key=="clock.cycling"){if(value!="true"&&value!="false")throw std::invalid_argument("Expected true/false");result.cycling=value=="true";}
            else if(key=="clock.rate"){result.rate=number(value);if(result.rate<0||result.rate>7200)throw std::invalid_argument("Rate must be 0..7200");}
            else if(key=="lighting.sun_strength"){result.sunStrength=static_cast<float>(number(value));if(result.sunStrength<0||result.sunStrength>4)throw std::invalid_argument("Sun strength must be 0..4");}
            else if(key=="lighting.exposure"){result.exposureBias=static_cast<float>(number(value));if(result.exposureBias<.3f||result.exposureBias>3)throw std::invalid_argument("Exposure must be .3..3");}
            else if(key=="lighting.haze_density"){result.hazeDensity=static_cast<float>(number(value));if(result.hazeDensity<0||result.hazeDensity>.03f)throw std::invalid_argument("Fog density must be 0...03");}
            else if(key=="fog.enabled"){if(value!="true"&&value!="false")throw std::invalid_argument("Expected true/false");result.fogEnabled=value=="true";}
            else if(key=="fog.height_falloff"){result.fogFalloff=static_cast<float>(number(value));if(result.fogFalloff<0||result.fogFalloff>.05f)throw std::invalid_argument("Falloff must be 0...05");}
            else if(key=="fog.base_height"){result.fogBase=static_cast<float>(number(value));if(result.fogBase< -50||result.fogBase>500)throw std::invalid_argument("Fog base must be -50..500 m");}
            else throw std::invalid_argument("Unknown key: "+key);
        }catch(const std::exception& e){throw std::runtime_error("Time settings line "+std::to_string(n)+": "+e.what());}
    }
    return result;
}
}
