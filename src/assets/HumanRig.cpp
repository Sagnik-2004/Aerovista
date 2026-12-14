#include "assets/HumanRig.hpp"
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <cmath>
namespace av {
glm::vec2 humanFootCycle(float phase,bool climbing){
    const float cycle=glm::two_pi<float>();phase=std::fmod(std::fmod(phase,cycle)+cycle,cycle);
    const float reach=climbing?.19f:.35f;
    if(phase<glm::pi<float>())return {reach*(1-2*phase/glm::pi<float>()),0};
    const float t=(phase-glm::pi<float>())/glm::pi<float>(),smooth=t*t*(3-2*t);
    return {reach*(2*smooth-1),std::sin(t*glm::pi<float>())*(climbing?.23f:.12f)};
}
void HumanRig::bind(const ModelAsset& asset){
    asset_=&asset;bind_=modelWorldMatrices(asset);nodes_.clear();
    for(std::size_t i=0;i<asset.nodes.size();++i)nodes_[asset.nodes[i].name]=static_cast<int>(i);
    units_=(asset.maximum.y-asset.minimum.y)/1.834f;
}
std::vector<glm::mat4> HumanRig::pose(const HumanMotion& motion)const{
    if(!asset_)return {};
    const auto& asset=*asset_;const float amount=std::clamp(motion.amount,0.f,1.f),phase=motion.phase;
    auto world=bind_;std::unordered_map<std::string,glm::mat4> deltas;
    const auto find=[&](const std::string& n){const auto i=nodes_.find(n);return i==nodes_.end()?-1:i->second;};
    auto refresh=[&](){world=modelWorldMatrices(asset,0,-1,deltas);};
    auto point=[&](int n){return glm::vec3(world[n][3]);};
    auto rotate=[&](const std::string& name,float angle,glm::vec3 axis){const int n=find(name);if(n<0)return;
        const auto local=glm::normalize(glm::inverse(glm::mat3(world[n]))*axis);
        if(!deltas.count(name))deltas[name]=glm::mat4(1);
        deltas[name]*=glm::rotate(glm::mat4(1),angle,local);refresh();
    };
    auto aim=[&](const std::string& name,int child,glm::vec3 target){const int n=find(name);if(n<0||child<0)return;
        auto from=glm::normalize(point(child)-point(n)),to=glm::normalize(target-point(n));
        auto axis=glm::cross(from,to);const float length=glm::length(axis);if(length<1e-6f)return;
        const auto local=glm::normalize(glm::inverse(glm::mat3(world[n]))*(axis/length));
        deltas[name]=glm::rotate(glm::mat4(1),std::acos(std::clamp(glm::dot(from,to),-1.f,1.f)),local);refresh();
    };
    const int hips=find("mixamorig:Hips");
    if(hips>=0){
        const float reach=std::max(std::abs(humanFootCycle(phase,motion.climbing).x),std::abs(humanFootCycle(phase+glm::pi<float>(),motion.climbing).x))*amount;
        // Lower the pelvis with stride extension, keeping stance ankles on their
        // targets rather than shortening an unreachable leg and lifting its foot.
        const glm::vec3 offset(std::sin(phase)*.014f*amount,-.025f*amount-reach*reach*.4f-std::clamp(motion.duck,0.f,1.f)*.23f,0);
        deltas[asset.nodes[hips].name]=glm::translate(glm::mat4(1),glm::inverse(glm::mat3(world[hips]))*(offset*units_));refresh();
    }
    rotate("mixamorig:Spine2",std::sin(phase)*.045f*amount,{0,1,0});
    if(motion.duck>0)rotate("mixamorig:Spine2",std::clamp(motion.duck,0.f,1.f)*.15f,{1,0,0});
    for(int side=0;side<2;++side){
        const auto prefix=std::string("mixamorig:")+(side==0?"Left":"Right");
        const float p=phase+side*glm::pi<float>();const auto cycle=humanFootCycle(p,motion.climbing)*amount;
        const int upper=find(prefix+"UpLeg"),knee=find(prefix+"Leg"),foot=find(prefix+"Foot"),toe=find(prefix+"ToeBase");
        if(upper>=0&&knee>=0&&foot>=0){
            const auto hip=point(upper);auto target=glm::vec3(bind_[foot][3])+glm::vec3(0,(cycle.y+motion.support[side])*units_,cycle.x*units_);
            const float a=glm::length(glm::vec3(bind_[knee][3]-bind_[upper][3])),b=glm::length(glm::vec3(bind_[foot][3]-bind_[knee][3]));
            auto direction=target-hip;const float length=glm::length(direction);direction/=std::max(length,.001f);
            const float d=std::clamp(length,std::abs(a-b)+.001f,a+b-.005f*units_);
            target=hip+direction*d;const float along=(a*a-b*b+d*d)/(2*d);
            const auto bend=glm::normalize(glm::vec3(0,0,1)-direction*direction.z);
            const auto kneepoint=hip+direction*along+bend*std::sqrt(std::max(0.f,a*a-along*along));
            aim(prefix+"UpLeg",knee,kneepoint);aim(prefix+"Leg",foot,target);
            if(toe>=0){auto toeTarget=point(foot)+glm::vec3(bind_[toe][3]-bind_[foot][3]);
                // Heel strike/toe-off is subtle; the contact sole remains level.
                toeTarget.y+=std::max(0.f,-cycle.x)*.09f*units_;aim(prefix+"Foot",toe,toeTarget);}
        }
        const int arm=find(prefix+"Arm"),elbow=find(prefix+"ForeArm"),hand=find(prefix+"Hand");
        if(arm>=0&&elbow>=0){const float sign=side==0?1.f:-1.f;
            const float armLength=glm::length(glm::vec3(bind_[elbow][3]-bind_[arm][3]));
            const auto elbowTarget=point(arm)+glm::normalize(glm::vec3(sign*.10f,-1,-std::cos(p)*.34f*amount))*armLength;
            aim(prefix+"Arm",elbow,elbowTarget);
            if(hand>=0){const float lower=glm::length(glm::vec3(bind_[hand][3]-bind_[elbow][3]));
                aim(prefix+"ForeArm",hand,point(elbow)+glm::normalize(glm::vec3(sign*.035f,-1,.12f-std::cos(p)*.15f*amount))*lower);}
        }
    }
    return world;
}
}
