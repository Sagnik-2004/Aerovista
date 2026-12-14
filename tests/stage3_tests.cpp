#include "world/Terrain.hpp"
#include "render/Frustum.hpp"
#include "render/Quality.hpp"
#include "flight/Aircraft.hpp"
#include "world/TimeOfDay.hpp"
#include <iostream>
#include <fstream>
#include <random>
#include <cmath>
#include <stdexcept>
#include <limits>
#include <chrono>
namespace {
void check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
template<class F>void rejects(F&& function,const char* message){bool rejected=false;try{function();}catch(const std::exception&){rejected=true;}check(rejected,message);}
}
int main(){
    try{
        av::Aircraft preview;auto highPose=preview.pose();highPose.position.y=420;preview.setPose(highPose);preview.fixedUpdate(1./120.);check(std::abs(preview.pose().position.y-420)<.001f,"high terrain viewpoint persists");
        const av::Frustum cube(glm::mat4(1));
        check(cube.visible({-.5f,-.5f,-.5f},{.5f,.5f,.5f}),"Frustum culled an inside box");
        check(cube.visible({.9f,-.5f,-.5f},{1.2f,.5f,.5f}),"Frustum culled an intersecting box");
        check(!cube.visible({2,0,0},{3,1,1}),"Right plane rejection failed");
        check(!cube.visible({0,0,2},{1,1,3}),"Far plane rejection failed");
        check(!cube.visible({0,0,-3},{1,1,-2}),"Near plane rejection failed");
        check(av::Quality::fromName("low").terrainCells==128&&av::Quality::fromName("high").textureSize==2048,"Preset values invalid");
        rejects([]{av::Quality::fromName("invalid");},"Bad quality accepted");
        for(int cells:{128,256}){av::Terrain terrain(cells);
        for(auto p:{glm::vec2(0,0),glm::vec2(10,250),glm::vec2(-60,-300),glm::vec2(70,90)})check(std::abs(terrain.sample(p.x,p.y).height)<1e-5,"Airport is not flat");
        const auto& mesh=terrain.geometry();check(mesh.vertices.size()==static_cast<std::size_t>((cells+1)*(cells+1)),"Terrain vertex count");check(mesh.indices.size()==static_cast<std::size_t>(cells*cells*6),"Terrain triangle count");
        std::mt19937 rng(47);std::uniform_real_distribution<float> unit(.001f,.999f);std::uniform_int_distribution<int> triangle(0,static_cast<int>(mesh.indices.size()/3)-1);
        for(int i=0;i<5000;++i){
            const int id=triangle(rng)*3;const auto a=mesh.vertices[mesh.indices[id]].position,b=mesh.vertices[mesh.indices[id+1]].position,c=mesh.vertices[mesh.indices[id+2]].position;
            float u=unit(rng),v=unit(rng);if(u+v>1){u=1-u;v=1-v;}const auto point=a+(b-a)*u+(c-a)*v;
            const auto sample=terrain.sample(point.x,point.z);check(sample.inside,"Interior query marked outside");
            check(std::abs(sample.height-point.y)<.0015f,"Query height differs from actual rendered triangle");
            const auto face=glm::normalize(glm::cross(b-a,c-a));check(glm::dot(sample.normal,face)>.9999f,"Query collision normal differs from triangle");
        }
        for(float t:{-2048.f,-2047.9f,0.f,2047.9f,2048.f}){auto s=terrain.sample(t,t);check(s.inside&&std::isfinite(s.height)&&s.normal.y>0,"Terrain boundary handling");}
        check(!terrain.sample(9999,0).inside,"Outside query was not flagged");
        rejects([&]{terrain.sample(std::numeric_limits<float>::quiet_NaN(),0);},"NaN terrain query accepted");
        const auto mask=av::makeRoadMask(256,terrain.extent());bool road=false;
        for(std::size_t i=0;i<mask.size();i+=4)road=road||mask[i]>0;check(road,"Road mask is empty");check(mask[0]==0,"Road spills to world boundary");
        av::TimeOfDay clock;clock.setHour(12);const auto day=clock.evaluate();clock.setHour(0);const auto night=clock.evaluate();
        check(day.sunStrength>1&&day.night<.001,"Noon lighting wrong");check(night.sunStrength==0&&night.night>.999,"Night sun remains on");
        check(glm::length(day.zenith)>glm::length(night.zenith)*10,"Night sky is not distinct");
        clock.setHour(av::TimeOfDay::parseTime("23:59"));check(clock.label()=="23:59","Exact HH:MM lost");clock.cycling=true;clock.rate=120;clock.advance(1);check(clock.label()=="00:01","Midnight wrap failed");
        clock.cycling=false;const auto fixed=clock.hour();clock.advance(100);check(clock.hour()==fixed,"Frozen environment advanced");
        clock.setHour(23.999);auto before=clock.evaluate();clock.setHour(.001);auto after=clock.evaluate();check(glm::length(before.horizon-after.horizon)<.001f,"Sky jumps at midnight");check(glm::length(before.sunDirection-after.sunDirection)<.002f,"Sun jumps at midnight");
        for(double hour=0;hour<24;hour+=.125){clock.setHour(hour);const auto e=clock.evaluate();check(std::abs(glm::length(e.sunDirection)-1)<1e-5,"Sun direction not normalised");check(std::isfinite(e.exposure)&&e.exposure>0&&e.night>=0&&e.night<=1,"Invalid environment state");}
        for(const auto* invalid:{"24:00","10:60","nan","1:3:4","-1"})rejects([&]{av::TimeOfDay::parseTime(invalid);},"Bad time accepted");
        const auto configPath=std::filesystem::temp_directory_path()/("av-stage3-time-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".ini");
        try{
            {std::ofstream out(configPath);out<<"[clock]\nhour=07:23\ncycling=true\nrate=90\n[lighting]\nexposure=1.2\n";}
            auto configured=av::TimeOfDay::load(configPath);check(configured.label()=="07:23"&&configured.cycling&&configured.rate==90,"Time config not applied");
            {std::ofstream out(configPath);out<<"[clock]\nrate=nan\n";}
            rejects([&]{av::TimeOfDay::load(configPath);},"Non-finite config accepted");
            {std::ofstream out(configPath);out<<"[clock]\nhour=08:00\nhour=09:00\n";}
            rejects([&]{av::TimeOfDay::load(configPath);},"Duplicate time config accepted");
        }catch(...){std::filesystem::remove(configPath);throw;}
        std::filesystem::remove(configPath);
        }
        std::cout<<"PASS: 10000 rendered-triangle height/normal comparisons, airport and world edges, road mask, all clock phases, exact HH:MM, freeze, midnight wrap and config validation, low/high quality and frustum\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
