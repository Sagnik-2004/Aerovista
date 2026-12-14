#include "assets/HumanRig.hpp"
#include "effects/Crash.hpp"
#include "game/AirportPopulation.hpp"
#include "game/BoardingStairs.hpp"
#include "flight/FlightSimulation.hpp"
#include "game/CameraRig.hpp"
#include <iostream>
#include <stdexcept>
#include <algorithm>
namespace {
void check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
int node(const av::ModelAsset& asset,const std::string& name){for(std::size_t i=0;i<asset.nodes.size();++i)if(asset.nodes[i].name==name)return static_cast<int>(i);throw std::runtime_error("Missing rig node: "+name);}
}
int main(){try{
    const std::filesystem::path root=PEOPLE_ROOT;
    av::ModelCache models;const auto pilot=models.load(root/"assets/models/pilot/pilot.gltf");
    check(std::any_of(pilot->materials.begin(),pilot->materials.end(),[](const auto& m){return m.name=="Captain gold insignia";}),"Captain insignia missing");
    check(pilot->primitives.size()>8,"Uniform accessories are missing");
    const auto civilian=models.load(root/"assets/models/pilot/civilian.gltf");check(civilian->triangles==8784,"Civilian unexpectedly wears pilot accessories");
    const auto female=models.load(root/"assets/models/passengers/female.gltf");
    check(female->skins.size()==1&&female->skins[0].joints.size()>30&&female->images.size()==8,"Female passenger rig or textures missing");
    int clip=-1;for(std::size_t i=0;i<female->animations.size();++i)if(female->animations[i].name=="walk")clip=static_cast<int>(i);
    check(clip>=0,"Female authored walk missing");
    const auto femaleA=av::modelWorldMatrices(*female,.2f,clip),femaleB=av::modelWorldMatrices(*female,.7f,clip);
    const int leg=node(*female,"legup.L");check(glm::length(glm::vec3(femaleA[leg][2]-femaleB[leg][2]))>.01f,"Female walk does not animate");
    check(av::humanFootCycle(.4f).y==0&&av::humanFootCycle(2.7f).y==0,"Contact foot lifts off the ground");
    check(av::humanFootCycle(4.7f).y>.1f&&av::humanFootCycle(4.7f,true).y>.2f,"Recovery foot has no clearance");
    av::HumanRig rig;rig.bind(*pilot);const auto a=rig.pose({0,1,false,{0,0}}),b=rig.pose({1.5f,1,false,{0,0}});
    const int foot=node(*pilot,"mixamorig:LeftFoot"),knee=node(*pilot,"mixamorig:LeftLeg");
    check(glm::length(glm::vec3(a[foot][3]-b[foot][3]))>5,"Pilot ankles do not move through the gait");
    check(glm::length(glm::vec3(a[knee][3]-b[knee][3]))>1,"Pilot knees do not bend");
    for(const auto& matrix:b)for(int c=0;c<4;++c)for(int r=0;r<4;++r)check(std::isfinite(matrix[c][r]),"Non-finite pilot pose");
    const auto upright=rig.pose({0,0,false,{0,0},0}),ducked=rig.pose({0,0,false,{0,0},1});const int head=node(*pilot,"mixamorig:Head");
    check(upright[head][3].y-ducked[head][3].y>15,"Pilot does not duck below the doorway");
    av::Terrain terrain(256,32768);av::SurfaceWorld world(&terrain);
    const auto parameters=av::FlightParameters::load(root/"config/b738.ini");av::FlightSimulation sim(parameters,&terrain);sim.spawn("hangar");
    av::Transform plane;plane.position=glm::vec3(sim.state().position);plane.rotation=glm::quat(sim.state().orientation);
    for(float angle:{0.f,45.f,90.f,180.f}){
        plane.rotation=glm::angleAxis(glm::radians(angle),glm::vec3(0,1,0))*glm::angleAxis(glm::radians(.5f),glm::vec3(1,0,0));
        const auto stairs=av::boardingStairs(plane,world);check(stairs.valid,"Measured door stairs not deployable");
        const auto threshold=plane.position+plane.rotation*glm::vec3(av::BoardingStairs::doorX,av::BoardingStairs::doorSill,av::BoardingStairs::doorZ);
        check(glm::length(stairs.threshold()-threshold)<.0001f,"Platform misses the door sill after aircraft rotation");
    }
    const auto exterior=models.load(root/"assets/models/b738/exterior.glb");check(node(*exterior,"door.forward.left")>=0,"Aircraft door is still welded shut");
    av::AirportPopulation population(terrain);std::vector<av::AirportPerson> people;population.sample(4,{120,2,25},people);
    check(people.size()>=14,"Airport population missing");
    bool man=false,woman=false,child=false,staff=false,crew=false;
    for(const auto& p:people){man|=!p.female&&!p.child;woman|=p.female&&!p.child;child|=p.child;staff|=p.role==av::AirportRole::AirportStaff;crew|=p.role==av::AirportRole::GroundCrew;
        check(p.feet.x>100,"Pedestrian enters the runway");check(std::abs(p.feet.y-world.sample(p.feet.x,p.feet.z).height)<.01,"Pedestrian floats above the apron");
        if(p.child){const auto parent=std::find_if(people.begin(),people.end(),[&](const auto& other){return other.id==p.family;});check(parent!=people.end()&&glm::length(parent->feet-p.feet)<2.1f,"Child left the family group");}
    }
    check(man&&woman&&child&&staff&&crew,"Airport demographic/role variants missing");
    sim.spawn("cruise");auto state=sim.state();state.position={160,12,105};state.velocity={0,-1,-78};state.orientation={1,0,0,0};state.angularVelocity={0,0,0};sim.setState(state);
    av::FlightInputs input;input.engineOn=false;input.throttle=0;av::GroundControls controls;controls.gearDown=false;
    for(int i=0;i<480&&!sim.ground().crashed;++i)sim.step(1./120.,input,controls);
    check(sim.ground().crashed&&sim.ground().reason.find("Scenery")!=std::string::npos,"Building impact not detected");
    check(glm::length(sim.ground().impactVelocity)>40,"Impact velocity was lost");
    plane.position=glm::vec3(sim.state().position);plane.rotation=glm::quat(sim.state().orientation);
    av::CrashSequence crash;crash.begin(plane,glm::vec3(sim.ground().impactVelocity),sim.ground(),true);
    const auto before=crash.parts()[3].position;std::vector<av::SmokeSprite> sprites;
    for(int i=0;i<120;++i)crash.step(1.f/120,world,{1,0,0});crash.sprites(sprites);
    check(crash.active()&&crash.age()>.99f&&glm::length(crash.parts()[3].position-before)>1,"Wreck freezes immediately on impact");
    check(!sprites.empty()&&sprites.size()<=256,"Crash particle budget violated");
    check(std::any_of(sprites.begin(),sprites.end(),[](const auto& s){return s.emissive>0;}),"High-energy dry impact has no fire");
    const auto stopped=sim.state().position;sim.step(.1,input,controls);check(glm::length(sim.state().position-stopped)<1e-9,"Flight controls continue moving a crashed aircraft");
    for(int i=0;i<2400;++i)crash.step(1.f/120,world,{1,0,0});
    for(const auto& p:crash.parts()){const auto floor=world.sample(p.position.x,p.position.z);check(std::isfinite(p.position.y)&&p.position.y>=floor.height-.001,"Wreck penetrates terrain or produces NaNs");}
    av::CameraRig camera;camera.orbitDistance=85;camera.orbitPitch=24;camera.crashView(crash.focus(),.016f,world);
    check(!world.obstacle(glm::dvec3(camera.target()),glm::dvec3(camera.eye()),.3),"Crash camera is hidden behind a building");
    crash.reset();sprites.clear();crash.sprites(sprites);check(!crash.active()&&sprites.empty(),"Reset leaves crash effects alive");
    auto water=sim.ground();water.impactWater=true;crash.begin(plane,{0,-40,0},water,true);crash.step(.05f,world,{0,0,0});crash.sprites(sprites);
    check(std::none_of(sprites.begin(),sprites.end(),[](const auto& s){return s.emissive>0;}),"Water impact emits fuel fire");
    sim.spawn("cruise");state=sim.state();const auto ground=world.sample(-14500,-7700);check(ground.normal.y<.7,"Mountain demo does not use a steep slope");state.position={-14500,ground.height+100,-7700};state.velocity={25,-42,-30};state.orientation=glm::angleAxis(glm::radians(-38.),glm::dvec3(1,0,0));state.angularVelocity={0,0,0};sim.setState(state);
    for(int i=0;i<1200&&!sim.ground().crashed;++i)sim.step(1./120.,input,controls);
    check(sim.ground().crashed&&sim.ground().reason.find("Scenery")==std::string::npos,"Mountain impact not detected");
    std::cout<<"PASS: uniform, authored female walk, contact gait, measured door docking, airport families/staff, building and mountain crashes, bounded aftermath and reset\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
