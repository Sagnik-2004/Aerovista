#include "effects/Smoke.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace av {
SmokePool::SmokePool(std::size_t capacity) : particles_(capacity) {
    if (!capacity || capacity > 4096) throw std::invalid_argument("Smoke capacity must be 1..4096");
    active_.reserve(capacity);
    free_.reserve(capacity);
    reset();
}
void SmokePool::reset() {
    active_.clear();
    free_.clear();
    for (std::size_t i = particles_.size(); i > 0; --i) free_.push_back(static_cast<unsigned>(i-1));
    emission_ = 0;
    random_ = 0x23a1bcdu;
    dropped_ = 0;
}
float SmokePool::random() {
    random_ ^= random_ << 13;
    random_ ^= random_ >> 17;
    random_ ^= random_ << 5;
    return static_cast<float>(random_ >> 8) / 16777216.f;
}
void SmokePool::integrate(SmokeParticle& p, float dt, glm::vec3 wind) {
    // Exact integration of dv/dt = drag*(wind + buoyancy - v).
    constexpr float drag = 1.1f;
    const auto target = wind + glm::vec3(0,.7f,0);
    const auto relative = p.velocity - target;
    const float decay = std::exp(-drag*dt);
    const float travel = std::min(dt,-std::expm1(-drag*dt)/drag);
    p.position += p.velocity*travel + target*(dt-travel);
    p.velocity = target + relative*decay;
    p.age += dt;
}
void SmokePool::step(float dt, const SmokeEmitter& from, const SmokeEmitter& to, const SmokeSettings& settings) {
    if (!std::isfinite(dt) || dt < 0 || dt > .1f) throw std::invalid_argument("Smoke step must be 0..0.1 seconds");
    if (dt == 0) return;
    std::size_t i = 0;
    while (i < active_.size()) {
        const unsigned slot = active_[i];
        auto& p = particles_[slot];
        p.previousPosition = p.position;
        p.previousAge = p.age;
        integrate(p, dt, to.wind);
        if (p.age < p.lifetime) { ++i; continue; }
        free_.push_back(slot);
        active_[i] = active_.back();
        active_.pop_back();
    }
    if (!settings.enabled || !to.engineOn) { emission_ = 0; return; }
    const double rate = std::clamp(settings.rate*(to.fighter?2.f:to.customExhaust?1.3f:1.f),0.f,120.f) *
                        (settings.trail ? 1.f : .35f + .65f*std::clamp(to.throttle,0.f,1.f));
    if (rate == 0) { emission_ = 0; return; }
    const double before = emission_;
    emission_ += rate * dt;
    const auto count = static_cast<unsigned>(std::floor(emission_));
    emission_ -= count;
    for (unsigned n = 0; n < count; ++n) {
        if (free_.empty()) { ++dropped_; continue; }
        const float birthTime = std::clamp(static_cast<float>((1.0-before+n)/rate),0.f,dt);
        const auto pose = interpolate(from.pose, to.pose, birthTime/dt);
        const int engine=active_.size()%std::max(to.engines,1);
        const auto local = to.customExhaust&&!settings.trail?to.exhaust[engine%4]:to.transport?(settings.trail?glm::vec3(0,.3f,19.f):glm::vec3((engine%2?1.f:-1.f)*(5.2f+(engine/2)*5.f),-1.3f,-1.8f+(engine/2)*3.f)):(settings.trail ? glm::vec3(0,.12f,3.5f) : glm::vec3(.55f,-.20f,-1.25f));
        const unsigned slot = free_.back();
        free_.pop_back();
        active_.push_back(slot);
        auto& p = particles_[slot];
        p.position = glm::vec3(pose.matrix()*glm::vec4(local,1));
        p.previousPosition = p.position;
        p.velocity = glm::mix(from.velocity,to.velocity,birthTime/dt) * (settings.trail ? .6f : to.fighter?.8f:.25f)
                   + pose.rotation*glm::vec3((random()-.5f)*.45f,.12f,to.fighter?12.f:1.8f);
        p.lifetime = std::clamp(settings.lifetime,1.f,10.f)*(.8f+.4f*random());
        p.radius = (settings.trail ? .22f : to.fighter?.24f:.14f)*(.75f+.5f*random());
        p.opacity = settings.trail ? .55f : to.fighter?.72f:.40f;
        p.expansion=to.fighter?.55f:.34f;p.tint=to.fighter?glm::vec3(.16f,.17f,.19f):glm::vec3(.62f,.62f,.60f);
        p.angle = random()*6.2831853f;
        p.age = 0;
        p.previousAge = -birthTime;
        integrate(p,dt-birthTime,to.wind);
    }
}
void SmokePool::sprites(float alpha, std::vector<SmokeSprite>& output) const {
    output.clear();
    alpha = std::clamp(alpha,0.f,1.f);
    for (unsigned slot : active_) {
        const auto& p = particles_[slot];
        const float age = glm::mix(p.previousAge,p.age,alpha);
        if (age < 0) continue;
        const float t = age/p.lifetime;
        const float fadeIn = std::clamp(age/.16f,0.f,1.f);
        const float fadeOut = (1.f-t)*(1.f-t);
        output.push_back({glm::mix(p.previousPosition,p.position,alpha),
                          p.radius + age*p.expansion, p.opacity*fadeIn*fadeOut, p.angle+age*.12f,glm::vec3(0),p.tint});
    }
}
}

namespace av {
glm::vec3 fighterExhaustColour(float throttle){
    const glm::vec3 colours[]={{.9f,.035f,.01f},{1,.22f,.018f},{1,.72f,.08f},{.16f,.38f,1},{.55f,.16f,1}};
    const float t=std::clamp(throttle,0.f,1.f)*4;const int i=std::min(3,int(t));const float f=glm::smoothstep(0.f,1.f,t-i);return glm::mix(colours[i],colours[i+1],f);
}
void appendFighterExhaust(const SmokeEmitter& e,float seconds,std::vector<SmokeSprite>& out,bool detailed){
    if(!e.fighter||!e.engineOn)return;
    const float power=glm::smoothstep(.12f,1.f,e.throttle),length=.5f+power*5.5f;const auto axis=e.pose.rotation*glm::vec3(0,0,1);
    for(int engine=0;engine<2;++engine){const auto nozzle=glm::vec3(e.pose.matrix()*glm::vec4(e.exhaust[engine],1));
        SmokeSprite glow;glow.kind=10;glow.position=nozzle+axis*.04f;glow.radius=.30f;glow.opacity=.4f+.35f*power;glow.tint=fighterExhaustColour(e.throttle);glow.emissive=1.5f+power*2;out.push_back(glow);
        SmokeSprite plume;plume.kind=11;plume.position=nozzle+axis*(length*.5f+.06f);plume.streak=axis*length;
        plume.radius=.31f+.09f*power;plume.opacity=.48f+.32f*power;plume.tint=fighterExhaustColour(e.throttle);plume.emissive=1.5f+power*3.5f;plume.animation=seconds;out.push_back(plume);
        if(detailed){plume.radius*=.48f;plume.streak*=.85f;plume.position=nozzle+axis*(length*.425f+.06f);plume.opacity*=.45f;plume.tint=glm::mix(plume.tint,glm::vec3(.4f,.6f,1),.35f);out.push_back(plume);}
    }
}
}
