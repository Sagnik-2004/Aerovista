#include "game/BoardingStairs.hpp"
#include "game/Player.hpp"
#include "assets/ModelAsset.hpp"
#include "render/Occlusion.hpp"
#include <iostream>
#include <stdexcept>
namespace {void check(bool value,const char* message){if(!value)throw std::runtime_error(message);}}
int main(){try{
    av::BoxOcclusion occlusion;const auto projection=glm::perspective(glm::radians(65.f),1.f,.1f,100.f);occlusion.reset(projection,{0,0,0});occlusion.add({0,0,-5},{2,2,.1f});
    check(occlusion.hidden({-.5f,-.5f,-11},{.5f,.5f,-10}),"Fully hidden scenery was not rejected");
    check(!occlusion.hidden({-.5f,-.5f,-3},{.5f,.5f,-2}),"Occlusion removed scenery in front of a wall");
    check(!occlusion.hidden({3,-.5f,-7},{4,.5f,-6}),"Occlusion removed scenery beside a wall");
    check(!occlusion.hidden({-.5f,-.5f,-6},{.5f,.5f,-4}),"Occlusion removed a box crossing a wall");
    av::ModelAsset simple;simple.nodes.resize(3);simple.nodes[0].skin=0;
    av::ModelSkin skin;skin.joints={1,2};skin.inverseBind={glm::mat4(1),glm::mat4(1)};simple.skins.push_back(skin);
    av::ModelPrimitive primitive;av::ModelVertex vertex;vertex.position={1,0,0};vertex.weights={.25f,.75f,0,0};vertex.joints={0,1,0,0};primitive.vertices.push_back(vertex);simple.primitives.push_back(primitive);
    std::vector<glm::mat4> pose={glm::mat4(1),glm::translate(glm::mat4(1),{0,2,0}),glm::translate(glm::mat4(1),{0,6,0})};
    const auto deformed=av::skinModelPrimitive(simple,0,0,pose);
    check(glm::length(deformed[0].position-glm::vec3(1,5,0))<1e-5f,"Weighted skin deformation is incorrect");
    check(simple.primitives[0].vertices[0].position==glm::vec3(1,0,0),"Skinning mutated the shared source");
    simple.primitives[0].vertices[0].joints[0]=99;bool rejected=false;try{av::skinModelPrimitive(simple,0,0,pose);}catch(...){rejected=true;}check(rejected,"Invalid skin index accepted");
    av::ModelCache cache;const auto human=cache.load(std::filesystem::path(PILOT_ROOT)/"assets/models/pilot/pilot.gltf");
    check(human->triangles>9000&&human->skins.size()==1&&human->skins[0].joints.size()==52,"Human asset is incomplete");
    check(human->images.size()==2&&human->materials[0].normalTexture>=0,"Human textures are missing");
    const auto bind=av::modelWorldMatrices(*human);std::unordered_map<std::string,glm::mat4> changes;
    changes["mixamorig:LeftUpLeg"]=glm::rotate(glm::mat4(1),.4f,glm::vec3(1,0,0));const auto walk=av::modelWorldMatrices(*human,0,-1,changes);
    std::size_t moved=0;
    for(int primitive:human->nodes[1].primitives){
        const auto idle=av::skinModelPrimitive(*human,1,primitive,bind),moving=av::skinModelPrimitive(*human,1,primitive,walk);
        for(std::size_t i=0;i<idle.size();++i){moved+=glm::length(idle[i].position-moving[i].position)>.001f;check(std::abs(glm::length(moving[i].normal)-1)<.001,"Invalid animated normal");}
    }
    check(moved>100,"Human skeleton does not deform the legs");
    av::Terrain terrain(256,32768);av::SurfaceWorld world(&terrain);
    const auto parameters=av::FlightParameters::load(std::filesystem::path(PILOT_ROOT)/"config/b738.ini");av::FlightSimulation sim(parameters,&terrain);sim.spawn("hangar");
    av::Transform plane;plane.position=glm::vec3(sim.state().position);plane.rotation=glm::quat(sim.state().orientation);
    const auto stairs=av::boardingStairs(plane,world);check(stairs.valid,"Hangar stairs cannot be deployed");
    check(stairs.vehicleObstacle(stairs.point({-6.4f,0,av::BoardingStairs::doorZ-1.4f})),"Stair truck cab has no walking collision");
    float previous=-1;for(int i=0;i<av::BoardingStairs::steps;++i){const float t=(i+.5f)/av::BoardingStairs::steps;const auto p=stairs.point({glm::mix(av::BoardingStairs::bottomX,av::BoardingStairs::topX,t),0,av::BoardingStairs::doorZ});float h=0;
        check(stairs.surface(p,h)&&h>previous,"Stair treads do not rise monotonically");check(std::abs(h-stairs.point({0,stairs.height*(i+1)/av::BoardingStairs::steps,0}).y)<.001,"Walking tread disagrees with stair geometry");previous=h;
    }
    av::Player pilot;pilot.setTransport(true);pilot.reset();
    const auto parked=av::parkedState(sim,true,false,0);check(!pilot.interact(plane,parked,world),"Boarding succeeded away from stairs");
    auto delta=stairs.bottom()-pilot.feet();pilot.look(glm::degrees(std::atan2(delta.x,-delta.z))-90,0);
    for(int i=0;i<1200&&glm::length(pilot.feet()-stairs.bottom())>1;++i)pilot.walk(1./120.,{0,1},true,world,plane);
    auto unsafe=parked;unsafe.engineOn=true;check(!pilot.interact(plane,unsafe,world),"Stairs boarding with running engines succeeded");
    check(pilot.interact(plane,parked,world)&&pilot.boarding()&&pilot.onFoot(),"Stairs did not begin visible boarding");
    float maximum=0;int ticks=0;
    while(pilot.onFoot()&&ticks++<1500){pilot.walk(1./120.,{0,0},false,world,plane);maximum=std::max(maximum,pilot.feet().y);}
    check(!pilot.onFoot()&&!pilot.boarding()&&maximum>2.8&&ticks>180,"Pilot teleported instead of climbing to the door");
    check(pilot.interact(plane,parked,world)&&pilot.onFoot()&&glm::length(pilot.feet()-stairs.platform())<.05,"Exit does not place the pilot on the stairs platform");
    for(int i=0;i<1000&&glm::length(pilot.feet()-stairs.bottom())>.3f;++i)pilot.walk(1./120.,{0,1},false,world,plane);
    check(pilot.feet().y<.25,"Pilot cannot walk down the staircase");
    std::cout<<"PASS: weighted skinning, source immutability, invalid joints, textured human rig, step surfaces, safe visible boarding and manual descent\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
