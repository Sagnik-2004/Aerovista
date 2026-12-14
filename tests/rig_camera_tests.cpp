#include "assets/AircraftRig.hpp"
#include "game/Fleet.hpp"
#include "game/CameraRig.hpp"
#include "effects/Crash.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
namespace {
void check(bool value,const std::string& message){if(!value)throw std::runtime_error(message);}
bool same(const glm::mat4& a,const glm::mat4& b){for(int c=0;c<4;++c)if(glm::length(a[c]-b[c])>.0001f)return false;return true;}
int node(const av::ModelAsset& asset,const char* name){for(std::size_t i=0;i<asset.nodes.size();++i)if(asset.nodes[i].name==name)return int(i);throw std::runtime_error("Missing node");}
}
int main(){try{
    const std::filesystem::path root=REPAIR_ROOT;av::ModelCache cache;
    const auto mig=cache.load(root/av::aircraftFleet()[4].exterior);const auto bind=av::modelWorldMatrices(*mig);
    const std::array<std::string,4> kinds={"aileron.","elevator.","rudder.","flap."};
    for(int control=0;control<4;++control)for(float angle:{-.35f,0.f,.35f,.52f}){
        av::AircraftRigState state;
        if(control==0)state.aileron=angle;else if(control==1)state.elevator=angle;else if(control==2)state.rudder=angle;else state.flaps=angle;
        const auto moved=av::modelWorldMatrices(*mig,0,-1,av::aircraftRigDeltas(*mig,state));
        for(std::size_t n=0;n<mig->nodes.size();++n){const auto& name=mig->nodes[n].name;
            if(name.rfind(kinds[control],0)!=0){check(same(bind[n],moved[n]),"Control moves an unrelated part: "+name);continue;}
            check(glm::length(bind[n][3]-moved[n][3])<.0001f,"Control pivot migrates: "+name);
            int hingeVertices=0;float hingeLow=1e9f,hingeHigh=-1e9f;
            for(int p:mig->nodes[n].primitives)for(const auto& v:mig->primitives[p].vertices){
                const glm::vec3 before=bind[n]*glm::vec4(v.position,1),after=moved[n]*glm::vec4(v.position,1);
                if(control==0||control==3)check(before.z<5.01f&&std::abs(before.x)<4.91f,"Wing control contains tail or wingtip equipment");
                if(control==1)check(before.z>5.09f&&std::abs(before.x)<4.01f,"Stabilator includes another aircraft part");
                if(control==2)check(before.y>.29f&&before.y<1.66f&&before.z>6.29f,"Rudder includes the fixed fin");
                if(control==1)continue; // All-moving stabilators turn on their root pins.
                const bool vertical=control==2;const float distance=vertical?glm::length(glm::vec2(v.position.x,v.position.z)):glm::length(glm::vec2(v.position.y,v.position.z));
                if(distance<.055f){++hingeVertices;hingeLow=std::min(hingeLow,v.position[vertical?1:0]);hingeHigh=std::max(hingeHigh,v.position[vertical?1:0]);check(glm::length(after-before)<.030f,"Leading seam detaches under input: "+name);}
            }
            if(control!=1)check(hingeVertices>=4&&hingeHigh-hingeLow>.45f,"Hinge misses the authored surface edge: "+name);
        }
    }
    const auto cessna=cache.load(root/av::aircraftFleet()[3].exterior);const int prop=node(*cessna,"propeller");const auto rest=av::modelWorldMatrices(*cessna);
    const glm::vec3 shaft(-.00006781f,.17325612f,-2.82055623f),axis=glm::normalize(glm::vec3(0,-.02522951f,.99968168f));
    check(glm::length(glm::vec3(rest[prop][3])-shaft)<.002f,"Cessna spins about its blade bounding box instead of the native shaft");
    for(int phase=0;phase<24;++phase){av::AircraftRigState state;state.fan=phase*glm::two_pi<float>()/24/6;const auto spun=av::modelWorldMatrices(*cessna,0,-1,av::aircraftRigDeltas(*cessna,state));
        for(std::size_t n=0;n<cessna->nodes.size();++n)if(int(n)!=prop)check(same(rest[n],spun[n]),"Propeller moves another component");
        for(int p:cessna->nodes[prop].primitives)for(const auto& v:cessna->primitives[p].vertices){const glm::vec3 before=glm::vec3(rest[prop]*glm::vec4(v.position,1))-shaft,after=glm::vec3(spun[prop]*glm::vec4(v.position,1))-shaft;
            check(std::abs(glm::dot(before,axis)-glm::dot(after,axis))<.001f,"Propeller blade moves along its shaft");
            check(std::abs(glm::length(glm::cross(before,axis))-glm::length(glm::cross(after,axis)))<.001f,"Propeller blade wobbles around its shaft");
        }
    }
    av::Terrain terrain(256,32768);av::SurfaceWorld world(&terrain);av::Transform pose;pose.position={0,10,0};
    av::CameraRig camera;camera.setMode(av::CameraMode::Chase);camera.chaseDistance=80;camera.update(.016f,pose,pose,true);const auto beforeCrash=camera.projection(1920,1080);camera.beginCrashView(pose.position,80);
    check(std::abs(beforeCrash[1][1]-camera.projection(1920,1080)[1][1])<.00001f,"Crash switches field of view and changes apparent zoom");
    check(camera.orbitDistance>80&&camera.orbitDistance<87,"Crash camera pulls back too far");
    camera.zoom(-25);const float chosen=camera.orbitDistance;camera.turn(43,11);const float yaw=camera.orbitYaw,pitch=camera.orbitPitch;
    for(int tick=0;tick<1200;++tick)camera.crashView(pose.position,1.f/60,world);
    check(std::abs(camera.orbitDistance-chosen)<.001f,"Crash camera overwrites wheel zoom");
    check(camera.orbitYaw==yaw&&camera.orbitPitch==pitch,"Crash camera overrides user look");
    check(std::abs(glm::length(camera.eye()-camera.target())-chosen)<.01f,"Crash camera does not use the chosen zoom");
    camera.orbitYaw=90;camera.orbitPitch=5;camera.orbitDistance=150;
    for(int tick=0;tick<240;++tick)camera.crashView({100,5,22},1.f/60,world);
    check(camera.orbitYaw==90&&camera.orbitPitch==5,"Camera rotates itself instead of clipping before an obstacle");
    check(!world.obstacle(camera.target(),camera.eye(),.3),"User-controlled crash camera enters a building");
    av::GroundReport hit;hit.impactPoint={0,0,0};hit.impactNormal={0,1,0};av::CrashSequence crash;crash.begin(pose,{0,-25,-65},hit,true);
    for(int tick=0;tick<1800;++tick){crash.step(1.f/120,world,{1,0,0});check(glm::length(crash.cameraTarget()-crash.parts()[0].position)<.001f,"Rising smoke drags the camera away from the wreck");}
    std::cout<<"PASS: isolated native MiG surfaces and attached hinges for both input directions/all flaps, native Cessna shaft through 24 phases, modest crash pullback, persistent user zoom/look and collision clipping\n";
    return 0;
}catch(const std::exception& error){std::cerr<<"FAIL: "<<error.what()<<'\n';return 1;}}
