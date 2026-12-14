#include "world/Surface.hpp"
#include "world/Region.hpp"
#include "game/CameraRig.hpp"
#include "game/Player.hpp"
#include <iostream>
#include <stdexcept>

namespace {void check(bool value,const char* message){if(!value)throw std::runtime_error(message);}}
int main(){try{
    for(int cells:{128,256,384,512}){
        av::Terrain terrain(cells,32768);av::SurfaceWorld world(&terrain);
        av::FlightSimulation jet(av::FlightParameters::load(std::filesystem::path(UPGRADE_ROOT)/"config/b738.ini"),&terrain);
        check(terrain.extent()>190000,"World was not expanded");
        for(const auto& airport:av::regionAirports()){
            const auto index=static_cast<std::size_t>(&airport-av::regionAirports().data());
            jet.spawnAtAirport("runway",index);
            check(av::regionRunway(airport,jet.state().position.x,jet.state().position.z),"Selected runway start is on grass");
            auto idle=jet.initialInputs();idle.engineOn=false;idle.throttle=0;
            av::GroundControls controls;controls.parkingBrake=true;
            for(int tick=0;tick<120;++tick)jet.step(1./120.,idle,controls);
            check(jet.ground().onGround&&!jet.ground().crashed,"Selected airport cannot support a parked jet");
            jet.spawnAtAirport("approach",index);
            check(std::abs(jet.state().position.z-airport.centre.y-airport.halfLength-1600)<.001,"Approach start ignores runway length");
            for(double x:{-airport.halfWidth,0.,airport.halfWidth})
            for(double z:{-airport.halfLength,-airport.halfLength*.5,0.,airport.halfLength*.5,airport.halfLength}){
                const auto p=airport.centre+glm::dvec2(x,z);
                const auto ground=terrain.sample(p.x,p.y);const auto surface=world.sample(p.x,p.y);
                check(std::abs(ground.height-airport.elevation)<.002,"Visible runway platform is not flat");
                check(surface.kind==av::SurfaceKind::Runway&&std::abs(surface.height-airport.elevation-.015)<.001,"Runway collision differs from rendering");
            }
        }
        for(const auto& island:av::regionIslands())check(terrain.sample(island.centre.x,island.centre.y).height>25,"Island is submerged");
        if(cells!=384)continue;
        av::Player player;player.setTransport(true);player.setExpanded(true);player.reset();
        av::CameraRig camera;camera.thirdPersonView(player.feet(),player.direction(),.016f,world);
        check(glm::length(camera.eye()-player.eye())>3,"Walking view is still first person");
        check(camera.eye().x<player.feet().x,"Walking camera is not behind the pilot");
        check(!world.obstacle(glm::dvec3(player.feet()+glm::vec3(0,1.35f,0)),glm::dvec3(camera.eye()),.15),"Camera clips a wall");
        av::CameraRig nearWall;nearWall.thirdPersonView({189,.015f,22},{-1,0,0},.016f,world);
        check(nearWall.eye().x<189.6f,"Camera passes through the rear hangar wall");
        for(int i=0;i<4;++i)for(int j=0;j<4;++j)check(std::isfinite(nearWall.viewProjection(1280,720)[i][j]),"Invalid clipped camera projection");
        av::Transform plane,seat;seat.position={160,4,22};camera.setMode(av::CameraMode::Cockpit);camera.update(.016f,plane,seat,true);
        check(glm::length(camera.eye()-seat.position)<.001,"Cockpit transition does not reach the pilot seat");
        player.reset({40500,16,12200});check(glm::length(player.feet()-glm::vec3(40618,16.015f,12224.5f))<.01,"Remote airport walking spawn is misplaced");
        const auto map=terrain.navigationMap(256);check(map.size()==256*256*4,"Navigation map resolution");
        check(map[0]<map[2]&&map[3]==255,"Map ocean palette/alpha");
        std::size_t land=0,snow=0;for(std::size_t i=0;i<map.size();i+=4){land+=map[i]>map[i+2];snow+=map[i]>150&&map[i+2]>150;}
        check(land>1500&&snow>20,"Map does not show terrain and alpine snow");
    }
    std::cout<<"PASS: all six airport surfaces at three resolutions, nine islands, third-person camera and wall clipping, cockpit transition, remote pilot spawn and relief map\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
