#pragma once
#include "scene/Transform.hpp"
#include <cstdint>
#include <vector>
#include <array>

namespace av {
struct SmokeSettings {
    bool enabled = true, trail = false;
    float rate = 48.f, lifetime = 5.f;
};
struct SmokeEmitter {
    Transform pose;
    glm::vec3 velocity{0}, wind{0};
    float throttle = 0;
    int engines=2;bool engineOn = true,transport=false,fighter=false,customExhaust=false;
    std::array<glm::vec3,4> exhaust{};
};
struct SmokeParticle {
    glm::vec3 previousPosition{0}, position{0}, velocity{0};
    float previousAge = 0, age = 0, lifetime = 1, radius = .1f, opacity = .3f, angle = 0,expansion=.30f;
    glm::vec3 tint{1};
};
struct SmokeSprite {
    glm::vec3 position{0};
    float radius = 0, opacity = 0, angle = 0;
    glm::vec3 streak{0};
    glm::vec3 tint{1};float emissive=0;
    float kind=0; // 0 exhaust, 1 rain, 2 ripple, 3 flame, 4 bubble, 5 spray,
                  // 6 wave, 7/8 supplied explosion sequences, 9 billowing soot, 10 lamp glow.
    float animation=0,seed=0;
};
glm::vec3 fighterExhaustColour(float throttle);
void appendFighterExhaust(const SmokeEmitter& emitter,float seconds,std::vector<SmokeSprite>& output,bool detailed=true);
class SmokePool {
public:
    explicit SmokePool(std::size_t capacity = 384);
    void reset();
    void step(float dt, const SmokeEmitter& from, const SmokeEmitter& to, const SmokeSettings& settings);
    void sprites(float alpha, std::vector<SmokeSprite>& output) const;
    std::size_t alive() const { return active_.size(); }
    std::size_t capacity() const { return particles_.size(); }
    std::uint64_t dropped() const { return dropped_; }
private:
    void integrate(SmokeParticle& particle, float dt, glm::vec3 wind);
    float random();
    std::vector<SmokeParticle> particles_;
    std::vector<unsigned> active_, free_;
    double emission_ = 0;
    std::uint32_t random_ = 0x23a1bcdu;
    std::uint64_t dropped_ = 0;
};
}
