#include "world/Scenery.hpp"
#include "world/SceneryLayout.hpp"
#include "world/Region.hpp"
#include "world/Lighting.hpp"
#include "render/Mesh.hpp"
#include <map>
#include <array>
#include <random>
#include <cmath>
namespace av {
std::vector<SceneryPatch> sceneryGeometry(const Terrain& terrain) {
    if(!terrain.expanded())return {};
    std::map<std::pair<int,int>,SceneryPatch> batches;
    const auto cube=boxGeometry();
    auto box=[&](SceneryPatch& patch,glm::vec3 p,glm::vec3 s,glm::vec3 colour,bool detail){
        auto add=[&](Geometry& g){const auto base=static_cast<unsigned>(g.vertices.size());
            for(auto v:cube.vertices){v.position=p+v.position*s;v.tint=colour;
                if(std::abs(v.normal.y)>.5f)v.uv={v.position.x*.20f,v.position.z*.20f};
                else if(std::abs(v.normal.x)>.5f)v.uv={v.position.z*.095f,v.position.y*.075f};
                else v.uv={v.position.x*.095f,v.position.y*.075f};
                g.vertices.push_back(v);patch.minimum=glm::min(patch.minimum,v.position);patch.maximum=glm::max(patch.maximum,v.position);}
            for(auto i:cube.indices)g.indices.push_back(base+i);
        };
        add(patch.nearMesh);if(!detail)add(patch.farMesh);
    };
    for(const auto& building:worldBuildings(terrain)){
        const auto p=building.centre;
        auto& patch=batches[{static_cast<int>(std::floor(p.x/512)),static_cast<int>(std::floor(p.z/512))}];
        if(!building.roof){box(patch,p,building.half,building.colour,building.detail);continue;}
        const glm::vec3 a(-1,-1,-1),b(1,-1,-1),c(1,-1,1),d(-1,-1,1),e(0,1,-1),f(0,1,1);
        auto triangle=[&](glm::vec3 u,glm::vec3 v,glm::vec3 w,glm::vec3 outward){
            u=p+u*building.half;v=p+v*building.half;w=p+w*building.half;
            if(glm::dot(glm::cross(v-u,w-u),outward)<0)std::swap(v,w);
            const auto normal=glm::normalize(glm::cross(v-u,w-u));
            for(auto* mesh:{&patch.nearMesh,&patch.farMesh}){
                const auto base=static_cast<unsigned>(mesh->vertices.size());
                for(auto point:{u,v,w}){mesh->vertices.push_back({point,normal,{point.x*.2f,point.z*.2f},building.colour});patch.minimum=glm::min(patch.minimum,point);patch.maximum=glm::max(patch.maximum,point);}
                mesh->indices.insert(mesh->indices.end(),{base,base+1,base+2});
            }
        };
        triangle(a,d,f,{-1,1,0});triangle(a,f,e,{-1,1,0});triangle(b,e,f,{1,1,0});triangle(b,f,c,{1,1,0});
        triangle(a,e,b,{0,0,-1});triangle(d,c,f,{0,0,1});
    }
    for(const auto& lamp:worldLights(terrain)){if(lamp.ceiling())continue;const auto p=lamp.position;auto& patch=batches[{int(std::floor(p.x/512)),int(std::floor(p.z/512))}];
        const auto parts=lightFixture(lamp);const bool marker=lamp.marker();
        box(patch,glm::vec3(parts[0].centre),glm::vec3(parts[0].half),{.18f,.20f,.20f},false);
        box(patch,glm::vec3(parts[1].centre),glm::vec3(parts[1].half),{.26f,.28f,.28f},true);
        box(patch,p+(marker?glm::vec3(0,.07f,0):glm::vec3(.5f,-.14f,0)),marker?glm::vec3(.10f,.008f,.10f):glm::vec3(.4f,.035f,.20f),marker?glm::vec3(.15f,.35f,-2):glm::vec3(1,.65f,-1.35f),false);
    }
    std::vector<SceneryPatch> out;for(auto& pair:batches){if(pair.second.farMesh.indices.empty())pair.second.farMesh=pair.second.nearMesh;out.push_back(std::move(pair.second));}
    return out;
}
}
