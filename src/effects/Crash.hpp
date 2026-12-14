#pragma once
#include "effects/Smoke.hpp"
#include "flight/GroundContact.hpp"
#include <array>
#include <algorithm>
#include <cmath>

namespace av {
// The visual aftermath has its own clock. Flight dynamics stops at impact;
// the wreck and particles keep moving until the user pauses or resets.
struct WreckPart {
    glm::vec3 position{0},velocity{0},spin{0};
    glm::vec3 half{.1f};
    glm::quat rotation{1,0,0,0};
    float radius=.3f;
};
struct WaterDisturbance {glm::vec3 position{0};float born=-1,energy=0;};
class CrashSequence {
public:
    static constexpr int sections=10,shards=28,structuralShards=40;
    void reset(){active_=false;age_=0;}
    void begin(const Transform& aircraft,glm::vec3 velocity,const GroundReport& impact,bool transport);
    void step(float dt,const SurfaceWorld& world,glm::vec3 wind);
    void sprites(std::vector<SmokeSprite>& out,bool detailed=true)const;
    bool active()const{return active_;}float age()const{return age_;}
    bool water()const{return water_;}float severity()const{return severity_;}
    bool fragmented()const{return severity_>.28f&&(!water_||age_>=3.2f);}
    float waterLevel()const{return waterLevel_;}
    glm::vec3 waterOrigin()const{return age_<3.2f?glm::vec3(parts_[0].position.x,waterLevel_,parts_[0].position.z):waterBlast_;}
    const std::array<WaterDisturbance,6>& waterDisturbances()const{return waterDisturbances_;}
    float waterSize()const{return (transport_?1.f:.4f)*std::clamp(std::pow(scale_.x*scale_.z,.25f),1.f,1.45f);}
    glm::vec3 focus()const;
    glm::vec3 cameraTarget()const;
    float viewRadius()const;
    glm::vec3 impact()const{return impact_;}
    glm::vec3 scale()const{return scale_;}
    float damageRadius()const{return building_?damageRadius_:0;}
    bool building()const{return building_;}
    glm::vec4 damage()const{return {impact_,damageRadius()};}
    const std::array<WreckPart,structuralShards>& structure()const{return structure_;}
    float flash()const;
    glm::vec3 buildingFlameAnchor(int site)const;
    float fireStrength()const;
    const std::array<WreckPart,sections+shards>& parts()const{return parts_;}
    static glm::vec3 centre(int section,bool transport);
    static int section(glm::vec3 body,bool transport);
private:
    std::array<WreckPart,sections+shards> parts_{};
    std::array<WreckPart,structuralShards> structure_{};
    std::array<WaterDisturbance,6> waterDisturbances_{};
    std::array<bool,sections> enteredWater_{};unsigned nextWaterDisturbance_=0;
    glm::vec3 waterBlast_{0};
    glm::vec3 scale_{1},structureCentre_{0},structureHalf_{0};
    float damageRadius_=0,waterLevel_=0,groundLevel_=0;bool building_=false;
    glm::vec3 impact_{0},normal_{0,1,0},wind_{0};
    float age_=0,severity_=0;bool active_=false,water_=false,transport_=false;
};
}
