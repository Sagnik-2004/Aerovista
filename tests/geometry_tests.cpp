#include "render/Mesh.hpp"
#include "world/Airport.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>

int main() {
    try {
        for(const auto& geometry:{av::boxGeometry(),av::sphereGeometry(),av::cylinderGeometry(),av::wingGeometry(),av::wingGeometry(true),av::finGeometry()}) {
            if(geometry.indices.empty() || geometry.indices.size()%3) throw std::runtime_error("Invalid triangle index count");
            for(const auto& v:geometry.vertices) {
                if(!std::isfinite(v.position.x+v.position.y+v.position.z) || !std::isfinite(v.normal.x+v.normal.y+v.normal.z)) throw std::runtime_error("Non-finite geometry");
                if(std::abs(glm::length(v.normal)-1.f)>.001f) throw std::runtime_error("Non-unit normal");
            }
            for(std::size_t i=0;i<geometry.indices.size();i+=3) {
                const auto a=geometry.indices[i],b=geometry.indices[i+1],c=geometry.indices[i+2];
                if(a>=geometry.vertices.size()||b>=geometry.vertices.size()||c>=geometry.vertices.size()) throw std::runtime_error("Index outside buffer");
                const auto& va=geometry.vertices[a];const auto& vb=geometry.vertices[b];const auto& vc=geometry.vertices[c];
                const auto face=glm::cross(vb.position-va.position,vc.position-va.position);
                if(glm::length(face)<1e-7f || glm::dot(face,va.normal+vb.normal+vc.normal)<=0) throw std::runtime_error("Degenerate or incorrectly wound face");
            }
        }
        const auto airport=av::airportGeometry();
        if(airport[1].vertices.size()!=180||airport[2].vertices.size()!=108||airport[3].vertices.size()!=2808)throw std::runtime_error("Airport batching lost boxes");
        for(const auto& group:airport){
            if(group.indices.empty())throw std::runtime_error("Empty airport batch");
            for(const auto& v:group.vertices)if(!std::isfinite(v.position.x+v.position.y+v.position.z)||glm::length(v.normal)<.999f||!std::isfinite(v.tint.x+v.tint.y+v.tint.z))throw std::runtime_error("Bad batched vertex");
        }
        std::cout<<"PASS: procedural geometry bounds, finite unit normals, non-degenerate CCW winding\n";return 0;
    } catch(const std::exception& e) {std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
