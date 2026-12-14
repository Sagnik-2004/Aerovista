#include "world/Features.hpp"
#include "world/Infrastructure.hpp"
#include "world/Surface.hpp"
#include "core/FramePacing.hpp"
#include "game/CameraRig.hpp"
#include <random>
#include <iostream>
#include <stdexcept>
namespace {void check(bool v,const char* message){if(!v)throw std::runtime_error(message);}}
int main(){try{
    for(int core:{256,384,512}){
        av::Terrain t(core,32768);const int n=t.cells()+1;
        check(t.extent()==196608,"Expanded world extent");
        for(int i=1;i<n;++i)check(t.coordinate(i)>t.coordinate(i-1),"Nonuniform grid order");
        for(int i=0;i<n;++i)for(auto p:{glm::vec2(t.coordinate(i),-98304),glm::vec2(t.coordinate(i),98304),glm::vec2(-98304,t.coordinate(i)),glm::vec2(98304,t.coordinate(i))})
            check(t.sample(p.x,p.y).height<av::Terrain::seaLevel-1,"Land reaches rectangular mesh perimeter");
        std::mt19937 rng(2026);const auto& mesh=t.geometry();std::uniform_int_distribution<unsigned> face(0,mesh.indices.size()/3-1);std::uniform_real_distribution<float> unit(.01,.99);
        for(int k=0;k<6000;++k){const auto f=3*face(rng);const auto a=mesh.vertices[mesh.indices[f]].position,b=mesh.vertices[mesh.indices[f+1]].position,c=mesh.vertices[mesh.indices[f+2]].position;float u=unit(rng),v=unit(rng);if(u+v>1){u=1-u;v=1-v;}const auto p=a+u*(b-a)+v*(c-a);const auto s=t.sample(p.x,p.z);
            check(s.inside&&std::abs(p.y-s.height)<.02,"Expanded rendered/query triangle mismatch");check(glm::dot(glm::normalize(glm::cross(b-a,c-a)),s.normal)>.999,"Expanded collision normal mismatch");}
        av::SurfaceWorld surfaces(&t);const auto& lake=av::inlandLake();
        auto wet=surfaces.sample(lake.centre.x,lake.centre.y);check(wet.kind==av::SurfaceKind::Water&&std::abs(wet.height-lake.level)<1e-5,"Inland lake surface");
        const auto bridges=av::prepareBridges(t);check(bridges.size()==2,"Bridge count");
        for(const auto& bridge:bridges){const double x=bridge.centre.x,z=bridge.centre.y;
            const auto deck=surfaces.sample(x,z);check(deck.kind==av::SurfaceKind::Bridge&&std::abs(deck.height-bridge.level)<.001,"Bridge deck surface");
            const auto under=surfaces.sample(x,z,bridge.level-10);check(under.kind==av::SurfaceKind::Water,"Underbridge flight treated as deck contact");
            check(!surfaces.obstacle({x,bridge.level-10,z-25},{x,bridge.level-10,z+25},.1),"Clear bridge underpass obstructed");
            check(surfaces.obstacle({x,bridge.level+5,z},{x,bridge.level-5,z},.1),"Bridge deck collision missing");
        }
        const auto geo=av::infrastructureGeometry(t)[0];
        for(std::size_t i=0;i<geo.indices.size();i+=3){const auto a=geo.vertices[geo.indices[i]].position,b=geo.vertices[geo.indices[i+1]].position,c=geo.vertices[geo.indices[i+2]].position;const auto p=(a+b+c)/3.f;bool found=false;
            for(const auto& bridge:bridges){double h;glm::dvec3 normal;if(av::bridgeSurface(bridge,p.x,p.z,h,normal)){check(std::abs(h-p.y)<.002,"Visible bridge triangle disagrees with physical ramp/deck");found=true;}}
            check(found,"Bridge geometry outside physical surface");}
    }
    av::FramePacing pacing;for(int i=0;i<240;++i){av::FrameSample s;s.total=i==100?200:16.67;pacing.observe(s);}check(pacing.hitches()==1&&pacing.maximum()==200&&pacing.p95()<17,"Frame pacing missed isolated stall");
    for(int i=0;i<240;++i){av::FrameSample s;s.total=16;pacing.observe(s);}check(pacing.maximum()==200,"Lifetime maximum lost old stall");
    av::CameraRig camera;camera.setMode(av::CameraMode::Cockpit);av::Transform plane,anchor;camera.lookYaw=21;camera.lookPitch=-8;camera.update(.016,plane,anchor,true);const auto initial=camera.cockpitProjection(1280,720,{-.51,1.28,-17.18});
    plane.position={45000,4000,-31000};plane.rotation=glm::angleAxis(.4f,glm::normalize(glm::vec3(1,2,3)));anchor=plane;camera.update(.016,plane,anchor,true);const auto moved=camera.cockpitProjection(1280,720,{-.51,1.28,-17.18});for(int i=0;i<4;++i)check(initial[i]==moved[i],"Local cockpit depends on world pose");
    std::cout<<"PASS: 18000 expanded triangle queries, submerged perimeter, lake, bridges and underpass collision, rendered ramp alignment, stall statistics, local cockpit projection\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
