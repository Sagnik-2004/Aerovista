#include "effects/Smoke.hpp"
#include "world/TimeOfDay.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <limits>
namespace {
void check(bool value,const char* message) { if(!value)throw std::runtime_error(message); }
}
int main() {
    try {
        av::SmokeEmitter emitter;
        av::SmokeSettings settings;
        settings.trail=true;
        settings.rate=120;
        settings.lifetime=1;
        av::SmokePool small(8);
        for(int i=0;i<1200;++i) {
            small.step(1.f/120,emitter,emitter,settings);
            check(small.alive()<=8,"Smoke pool exceeded its capacity");
        }
        check(small.alive()>0 && small.dropped()>0,"Capacity limit failed to skip excess emissions");
        settings.enabled=false;
        for(int i=0;i<240;++i)small.step(1.f/120,emitter,emitter,settings);
        check(small.alive()==0,"Expired smoke was not recycled");

        settings.enabled=true;
        settings.rate=60;
        settings.lifetime=5;
        av::SmokePool calm(256),wind(256);
        auto windy=emitter;
        windy.wind={6,0,-2};
        for(int i=0;i<120;++i) {
            calm.step(1.f/120,emitter,emitter,settings);
            wind.step(1.f/120,windy,windy,settings);
        }
        std::vector<av::SmokeSprite> a,b;
        calm.sprites(1,a);
        wind.sprites(1,b);
        check(a.size()==60 && a.size()==b.size(),"Emission rate depends on frame rounding");
        for(std::size_t i=0;i<a.size();++i) {
            check(b[i].position.x>=a[i].position.x-1e-5f && b[i].position.z<=a[i].position.z+1e-5f,
                  "Smoke failed to drift with the world wind");
            check(a[i].opacity>=0 && a[i].opacity<=1 && a[i].radius>0,"Invalid particle fade/size");
        }
        check(b.front().position.x>a.front().position.x+.5f,"Older particles failed to acquire wind speed");
        // Freeze emission, then verify wind relaxation, growth and lifetime fade.
        settings.enabled=false;
        calm.sprites(1,a);
        for(int i=0;i<120;++i)calm.step(1.f/120,emitter,emitter,settings);
        calm.sprites(1,b);
        check(a.size()==b.size() && b.front().radius>a.front().radius &&
              b.front().opacity<a.front().opacity,"Smoke failed to grow and fade with age");
        const auto frozen=b;
        calm.step(0,emitter,emitter,settings);
        calm.sprites(1,b);
        check(b.front().position==frozen.front().position,"Paused smoke moved");
        emitter.engineOn=false;
        calm.reset();
        settings.enabled=true;
        for(int i=0;i<120;++i)calm.step(1.f/120,emitter,emitter,settings);
        check(!calm.alive() && !calm.dropped(),"Stopped engine emitted smoke");

        // Newly emitted smoke follows the emitter segment rather than its endpoint.
        av::SmokePool moving(256);
        emitter.engineOn=true;
        auto end=emitter;
        end.pose.position.x=100;
        settings.rate=100;
        moving.step(.1f,emitter,end,settings);
        moving.sprites(1,b);
        check(b.size()==10 && b.front().position.x<20 && b.back().position.x>90,
              "Moving emitter left gaps from endpoint-only spawning");
        moving.reset();
        check(!moving.alive() && !moving.dropped(),"Reset retained an old plume");

        bool invalid=false;
        try { moving.step(std::numeric_limits<float>::quiet_NaN(),emitter,end,settings); }
        catch(const std::invalid_argument&) { invalid=true; }
        check(invalid,"Nonfinite smoke delta accepted");
        av::TimeOfDay clock;
        clock.hazeDensity=.002f;
        clock.fogFalloff=.02f;
        clock.fogBase=20;
        check(clock.evaluate().fogFalloff==.02f && clock.evaluate().hazeDensity==.002f,"Fog settings not evaluated");
        clock.fogEnabled=false;
        check(clock.evaluate().hazeDensity==0,"Fog toggle retained extinction");
        std::cout<<"PASS: bounded particle recycling, wind drift, fading, pause, engine cutoff, moving emitter, reset and fog switch\n";
        return 0;
    } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
