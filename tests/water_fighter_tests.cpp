#include "game/Fleet.hpp"
#include "effects/Crash.hpp"
#include "assets/ModelAsset.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
namespace {void check(bool value,const char* message){if(!value)throw std::runtime_error(message);}}
int main(){try{
    const std::filesystem::path root=WATER_ROOT;const auto p=av::fleetParameters(4,root);av::FlightDynamics fighter(p);fighter.spawn("cruise");
    check(std::abs(glm::length(fighter.state().velocity)-125)<.01,"Fighter cruise start is too fast");
    check(glm::length(fighter.forces(fighter.state(),fighter.spawnInputs()).total())<p.mass*p.gravity*.005,"Progressive throttle breaks cruise equilibrium");
    av::FlightState state;state.position={0,2000,0};av::FlightInputs stick;stick.engineOn=false;stick.roll=1;
    state.velocity={0,0,-150};const auto slow=fighter.forces(state,stick);state.velocity={0,0,-350};const auto fast=fighter.forces(state,stick);
    check(std::abs(fast.moment.z/slow.moment.z-1)<.001,"High-speed fighter roll becomes excessively sensitive");
    state.velocity={0,0,-125};fighter.setState(state);for(int i=0;i<120;++i)fighter.step(1./120,stick);
    check(std::abs(glm::degrees(fighter.state().angularVelocity.z))<55,"Fighter roll response is too abrupt");
    check(p.servoSeconds>=.35&&p.pitchDamping>=25&&p.spawnSpeed>av::fleetParameters(0,root).spawnSpeed,"Fighter ease-of-control profile lost its flight role");
    av::ModelCache cache;const auto splash=cache.load(root/"assets/effects/water/splash.glb");check(splash->triangles>1000&&splash->triangles<25000,"Splash mesh is missing or too expensive");
    av::Terrain terrain(256,32768);av::SurfaceWorld world(&terrain);
    for(int aircraft:{0,2,3,4,5})for(float speed:{30.f,85.f}){
        auto plane=av::fleetPose(aircraft,0);plane.position={18000,-4,20000};av::GroundReport hit;hit.impactWater=true;hit.impactPoint={18000,-8,20000};hit.impactNormal={0,1,0};av::CrashSequence crash;crash.begin(plane,{0,-speed*.4f,-speed},hit,aircraft!=3);
        bool fuel=false,blast=false,secondarySpray=false,ejected=false,lateFire=false,lateSmoke=false,lateRipples=false,reentry=false;std::size_t maximum=0;
        for(int tick=0;tick<14400;++tick){crash.step(1.f/120,world,{4,0,1});const auto& body=crash.parts()[0];check(body.velocity.y<1.5f,"Main fuselage launches off the water like a ground bounce");
            check(std::isfinite(body.position.y)&&crash.cameraTarget().y>=-7.51f,"Sinking produces an invalid underwater camera");
            if(crash.age()>2.3f&&crash.age()<2.4f){check(body.position.y+body.half.y>-8,"Fuselage disappears under the surface before the blast");check(body.position.y-body.half.y<-7.2,"Fuselage does not become partially immersed");}
            if(crash.age()>3.21f&&crash.age()<3.3f)for(int i=1;i<av::CrashSequence::sections;++i)ejected|=crash.parts()[i].velocity.y>2&&glm::length(glm::vec2(crash.parts()[i].velocity.x,crash.parts()[i].velocity.z))>2;
            for(const auto& event:crash.waterDisturbances())reentry|=event.born>3.2f;
            if(tick%12)continue;std::vector<av::SmokeSprite> sprites;crash.sprites(sprites);maximum=std::max(maximum,sprites.size());check(sprites.size()<256,"Water crash particle budget exceeded");
            if(crash.age()<1.35f)check(crash.fireStrength()==0,"Water burns immediately on impact");
            if(crash.age()>1.6f&&crash.age()<3.1f){fuel|=std::any_of(sprites.begin(),sprites.end(),[](const auto& p){return p.kind==3&&p.seed>=700;});check(!crash.fragmented(),"Aircraft breaks up before its delayed water detonation");}
            if(crash.age()>3.3f&&crash.age()<5.f){blast|=std::any_of(sprites.begin(),sprites.end(),[](const auto& p){return p.kind==7||p.kind==8;});secondarySpray|=std::any_of(sprites.begin(),sprites.end(),[](const auto& p){return p.kind==5;});}
            if(crash.age()>40&&crash.age()<45){lateFire|=crash.fireStrength()>.1;lateSmoke|=std::any_of(sprites.begin(),sprites.end(),[](const auto& p){return p.kind==9&&p.opacity>.2;});lateRipples|=std::any_of(sprites.begin(),sprites.end(),[](const auto& p){return p.kind==6&&p.opacity>.03;});}
        }
        check(ejected&&reentry,"Blast fragments do not rise, scatter and re-enter the water");
        check(lateFire&&lateSmoke&&lateRipples,"Water aftermath fades before 40 seconds");
        if(speed>40)check(fuel&&blast&&secondarySpray,"Water fuel ignition, delayed blast or second splash is absent");
        for(int i=0;i<av::CrashSequence::sections;++i)check(crash.parts()[i].position.y<-20,"A large aircraft section floats instead of sinking");
        int afloat=0;for(int i=av::CrashSequence::sections;i<av::CrashSequence::sections+av::CrashSequence::shards;++i)afloat+=crash.parts()[i].position.y>-8.5f;
        check(afloat>0&&afloat<=6,"Only a few small fragments should remain afloat");
    }
    std::cout<<"PASS: progressive fighter throttle, stable slower cruise and speed-aware controls; bounded supplied splash mesh; partial immersion, outward/upward fragment ejection, slow flooding, prolonged fire/smoke/ripples, surface ignition, delayed blast/secondary spray and only small floating fragments across five aircraft\n";return 0;
}catch(const std::exception& error){std::cerr<<"FAIL: "<<error.what()<<'\n';return 1;}}
