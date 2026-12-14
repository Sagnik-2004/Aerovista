#include "game/Fleet.hpp"
#include "game/BoardingStairs.hpp"
#include "game/AirportPopulation.hpp"
#include "flight/GroundContact.hpp"
#include "world/Lighting.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>
namespace {void check(bool x,const char* m){if(!x)throw std::runtime_error(m);}}
int main(){try{
    const std::filesystem::path root=APRON_ROOT;
    av::Terrain terrain(256,32768);av::SurfaceWorld world(&terrain);
    const auto lights=av::worldLights(terrain);
    av::AirportPopulation population(terrain);std::vector<av::AirportPerson> people;
    for(int a=0;a<6;++a){
        const auto& airport=av::regionAirports()[a];const glm::vec3 origin(airport.centre.x,airport.elevation,airport.centre.y);
        for(const auto& lamp:lights){const auto local=lamp.position-origin;
            if(lamp.ceiling())continue;
            check(!av::hangarExitLane(local.x,local.z),"Lamp blocks a hangar exit lane");
            // Test complete fixture footprints against the actual roof bounds,
            // including the open interior that wall collision alone misses.
            for(const auto& roof:av::fleetHangars(airport))if(roof.half.y<.5&&roof.half.x>5&&roof.half.z>5)
                for(const auto& part:av::lightFixture(lamp))
                    check(std::abs(part.centre.x-roof.centre.x)>part.half.x+roof.half.x+1||std::abs(part.centre.z-roof.centre.z)>part.half.z+roof.half.z+1,"Pole fixture is inside or against a hangar");}
        int ceilingCount=0;bool linear=false,ufo=false,flood=false;
        for(const auto& lamp:lights)if(lamp.ceiling()&&glm::length(lamp.position-origin)<1000){
            ++ceilingCount;linear|=lamp.mount==av::LightMount::LinearHighBay;ufo|=lamp.mount==av::LightMount::UfoHighBay;flood|=lamp.mount==av::LightMount::SealedFlood;
            check(av::lightDistanceWeight(lamp,lamp.position+glm::vec3(0,-5,0))>av::lightDistanceWeight(lamp,lamp.position+glm::vec3(-100,-5,0)),"Ceiling illumination fails to brighten gradually on approach");
            float last=av::lightDistanceWeight(lamp,lamp.position+glm::vec3(180,-2,0));for(int d=179;d>=0;--d){const float weight=av::lightDistanceWeight(lamp,lamp.position+glm::vec3(d,-2,0));check(weight>=last-.00001f&&weight-last<.02f,"Ceiling illumination jumps with distance");last=weight;}
            av::ObstacleHit hit;
            check(world.trace(glm::dvec3(lamp.position)-glm::dvec3(2,-.14,0),glm::dvec3(lamp.position)+glm::dvec3(2,.14,0),.01,hit)&&hit.light,"Suspended fixture has no matching physical geometry");
            check(!world.trace(glm::dvec3(lamp.position.x-1,origin.y+1,lamp.position.z),glm::dvec3(lamp.position.x+1,origin.y+1,lamp.position.z),.05,hit),"Ceiling light has an invisible pole extending to the floor");
        }
        check(ceilingCount>=36&&linear&&ufo&&flood,"Hangar ceiling lighting types are missing");
        for(const auto& roof:av::fleetHangars(airport))if(roof.half.y<.5&&roof.half.x>5&&roof.half.z>5){
            const auto count=std::count_if(lights.begin(),lights.end(),[&](const auto& lamp){return lamp.ceiling()&&std::abs(lamp.position.x-roof.centre.x)<roof.half.x&&std::abs(lamp.position.z-roof.centre.z)<roof.half.z&&lamp.position.y<roof.centre.y&&lamp.position.y>roof.centre.y-2;});
            check(count>=4,"An airport hangar has no complete ceiling-light installation");
        }
        for(int gate=0;gate<av::airportStyle(a).gates;++gate){const auto t=av::terminalStandPose(a,gate);
            check((t.rotation*glm::vec3(0,0,-1)).x<-.99,"Gate aircraft does not face runway");
            const int f=av::terminalFleetIndex(a,gate);const auto source=t.matrix()*av::fleetModelTransform(f);
            check((source*glm::vec4(0,0,-1,0)).x<-.99,"Imported gate aircraft faces terminal");
            const auto stairs=av::fleetBoardingStairs(f,t,world);
            const auto door=t.position+t.rotation*(av::aircraftFleet()[f].door*t.scale);
            check(stairs.valid&&glm::length(stairs.threshold()-door)<.02f,"Gate boarding stairs miss source door");
        }
        for(int f=0;f<6;++f){const auto pose=av::fleetPose(f,a);av::FlightDynamics flight(av::fleetParameters(f,root));av::GroundContact contact(&terrain);contact.reset(true);
            av::FlightState state;state.position=pose.position;state.orientation=pose.rotation;flight.setState(state);
            av::AircraftSystems systems;av::GroundControls controls;
            // Sweep each complete aircraft out of its hangar, including wing roots,
            // engines, wheels and the gap between the old wingtip/nose probes.
            for(int step=0;step<=100;++step){const auto before=flight.state();state=before;state.position.x=pose.position.x-step;state.velocity={-2,0,0};flight.setState(state);contact.resolve(flight,before,1./120,systems,controls);
                if(contact.report().crashed)throw std::runtime_error(std::string(airport.code)+" "+av::aircraftFleet()[f].id+" exit blocked at step "+std::to_string(step)+" point "+std::to_string(contact.report().impactPoint.x)+","+std::to_string(contact.report().impactPoint.y)+","+std::to_string(contact.report().impactPoint.z)+": "+contact.report().reason);
            }
            if(av::aircraftFleet()[f].stairs){const auto stairs=av::fleetBoardingStairs(f,pose,world);check(stairs.valid,"Parked jet stairs missing");
                const auto door=pose.position+pose.rotation*(av::aircraftFleet()[f].door*pose.scale);
                check(glm::length(stairs.threshold()-door)<.01f,"Scaled jet boarding platform misses sill");}
        }
        for(int f=0;f<6;++f){const auto pose=av::fleetPose(f,a);av::FlightDynamics flight(av::fleetParameters(f,root));av::GroundContact contact(&terrain);contact.reset(true);
            // The 80m widebody uses the apron to pass the retained trainer hangar,
            // then rejoins the taxi centreline before reaching the fleet hangars.
            const double lane=f==2?86:94;const bool detour=f==2&&a==0;
            av::FlightState before;before.position=glm::dvec3(origin)+glm::dvec3(detour?102:lane,pose.position.y-origin.y,-350);before.orientation={1,0,0,0};
            const std::array<glm::dvec2,3> route={glm::dvec2(detour?102:lane,-100),{lane,-70},{lane,620}};
            for(const auto& waypoint:route){auto after=before;after.position.x=origin.x+waypoint.x;after.position.z=origin.z+waypoint.y;flight.setState(after);
                contact.resolve(flight,before,1./120,{},{});if(contact.report().crashed)throw std::runtime_error(std::string(airport.code)+" "+av::aircraftFleet()[f].id+" taxiway obstructed: "+contact.report().reason);before=after;}
        }
        population.sample(4,origin+glm::vec3(130,2,10),people);
        check(people.size()>28,"Airport crowd was not increased");
        bool man=false,woman=false,child=false,staff=false,crew=false;
        for(const auto& p:people){man|=!p.child&&!p.female;woman|=!p.child&&p.female;child|=p.child;staff|=p.role==av::AirportRole::AirportStaff;crew|=p.role==av::AirportRole::GroundCrew;
            check(!world.obstacle(p.feet+glm::vec3(0,.8f,0),p.feet+glm::vec3(0,.8f,0),.3),"Crowd intersects an obstacle");
            if(p.child){const auto parent=std::find_if(people.begin(),people.end(),[&](const auto& other){return other.id==p.family;});check(parent!=people.end()&&glm::length(parent->feet-p.feet)<2.1f,"Child separated from family");}
        }
        check(man&&woman&&child&&staff&&crew,"Airport crowd roles missing");
        // Post at x=145,z=80 lies midway along the right wing, between probes.
        for(int f=0;f<6;++f){av::FlightDynamics flight(av::fleetParameters(f,root));av::GroundContact contact(&terrain);contact.reset(true);
            const auto scale=av::aircraftFleet()[f].scale;av::FlightState before;
            before.position=glm::dvec3(origin)+glm::dvec3(145-2.5*scale.x,(f<3?3.034:1.11)*scale.y,100);before.orientation={1,0,0,0};
            auto after=before;after.position.z-=40;after.velocity={0,0,-70};flight.setState(after);
            contact.resolve(flight,before,1./120,{},{});
            check(contact.report().crashed&&contact.report().reason.find("Light")!=std::string::npos,"Aircraft tunnels through a lamp between its point probes");
            check(!contact.report().impactStructure&&!contact.report().impactWater,"Light collision misclassified as a building/water impact");
        }
        av::ObstacleHit hit;check(world.trace(glm::dvec3(origin)+glm::dvec3(135,12,80),glm::dvec3(origin)+glm::dvec3(155,12,80),.1,hit)&&hit.light,"Lamp has no solid pedestrian/scenery collision");
        // Raised blue taxi lights must also collide, including their lamp heads.
        const auto bollard=std::find_if(lights.begin(),lights.end(),[&](const auto& l){return l.marker()&&glm::length(l.position-origin)<1400;});
        check(bollard!=lights.end(),"Taxi lights missing");
        check(world.trace(glm::dvec3(bollard->position)-glm::dvec3(2,0,0),glm::dvec3(bollard->position)+glm::dvec3(2,0,0),.05,hit)&&hit.light,"Taxi light fixture is not solid");
    }
    // An ordinary runway rollout must not hit flush markers with its tyres.
    av::LightContactHull tyre{{0,.31,0},{.35,.31,.31},true};av::ObstacleHit hit;
    check(!world.traceLights({0,.015,1390},{0,.015,1410},{1,0,0,0},&tyre,1,hit),"Flush threshold lights prevent runway rollout");
    const auto beacons=av::worldLightBeacons(terrain);std::vector<av::SmokeSprite> glows;
    av::appendNightLights(beacons,{160,2,22},0,glows);check(glows.empty(),"Lights glow in daylight");
    av::appendNightLights(beacons,{160,2,22},1,glows);check(!glows.empty(),"Night lights are missing");
    std::cout<<"PASS: six runway-facing apron fleets; 36 unobstructed hangar exits; exterior poles; suspended linear/UFO/flood luminaires with smooth night illumination; docked stairs; full-airframe swept lamp contacts; mixed airport crowds\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
