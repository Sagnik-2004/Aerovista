#include "flight/FlightSimulation.hpp"
#include "assets/ModelAsset.hpp"
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <glm/gtc/matrix_transform.hpp>
int main() {
    try {
        av::ModelCache cache;
        const auto model=cache.load(AIRCRAFT_MODEL);
        av::Terrain terrain(128);
        av::FlightSimulation sim({},&terrain);
        av::GroundControls ground;
        ground.flapDetent=2;
        auto input=sim.initialInputs();
        input.throttle=1;
        bool touched=false,lifted=false;
        double minimum=1e6;
        for(int tick=0;tick<3600 && !sim.ground().crashed;++tick) {
            input.pitch=sim.telemetry(input).tas>20?1:0;
            sim.step(1./120.,input,ground);
            touched|=sim.ground().tailContact;
            lifted|=sim.state().position.y>8;
            if(tick%12)continue;
            // Cover the full elevator range, including its lowest trailing edge.
            for(float deflection:{-.35f,0.f,.35f}) {
                const auto rotate=glm::rotate(glm::mat4(1),deflection,glm::vec3(1,0,0));
                const auto nodes=av::modelWorldMatrices(*model,0,-1,{{"elevator.left",rotate},{"elevator.right",rotate}});
                const auto root=glm::translate(glm::mat4(1),glm::vec3(sim.state().position))*glm::mat4_cast(glm::quat(sim.state().orientation));
                for(std::size_t n=0;n<model->nodes.size();++n) {
                    const auto matrix=root*nodes[n];
                    for(int index:model->nodes[n].primitives)
                        for(const auto& vertex:model->primitives[index].vertices) {
                            const auto local=glm::vec3(nodes[n]*glm::vec4(vertex.position,1));
                            if(local.z<2.8f)continue;
                            const auto world=glm::vec3(matrix*glm::vec4(vertex.position,1));
                            const auto surface=sim.world().sample(world.x,world.z);
                            if(surface.valid)minimum=std::min(minimum,double(world.y)-surface.height);
                        }
                }
            }
            // Full aft stick eventually stalls in flight. Stop after a clean lift.
            if(lifted)break;
        }
        if(!touched || !lifted || sim.ground().crashed || minimum<-.015)
            throw std::runtime_error("Takeoff clearance failed: min="+std::to_string(minimum)+
                                     " tail="+std::to_string(touched)+" airborne="+std::to_string(lifted)+
                                     " "+sim.ground().reason);
        std::cout<<"PASS: full-aft rotation, tail skid reaction, animated imported tail clearance "
                 <<minimum<<" m, and lift-off\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
