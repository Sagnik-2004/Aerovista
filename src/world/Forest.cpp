#include "world/Forest.hpp"
#include <random>
namespace av {
TreeSpecies treeSpecies(float x,float z,float h){
    if(x>41000&&z>7000&&z<39000)return h<190?TreeSpecies::Palm:TreeSpecies::Acacia;
    if(x< -32000&&z< -18000)return h<1250?TreeSpecies::SnowPine:TreeSpecies::Pine;
    if(h>1900)return TreeSpecies::SnowPine;
    if(h>500)return TreeSpecies::Pine;
    if(h<35&&x>20000)return TreeSpecies::Palm;
    return (static_cast<int>(std::floor(x/800)+std::floor(z/800))&3)==0?TreeSpecies::Birch:TreeSpecies::Oak;
}
Forest::Forest(const Terrain& terrain){
    SurfaceWorld world(&terrain);std::mt19937 random(8127);std::map<std::pair<int,int>,ForestPatch> batches;
    auto unit=[&](){return (random()%1000000)/1000000.f;};
    auto region=[&](glm::vec2 centre,glm::vec2 radius,int candidates){
        glm::vec2 cluster(0);float clusterRadius=240;
        for(int i=0;i<candidates;++i){
            if(i%500==0){cluster=centre+glm::vec2(unit()*2-1,unit()*2-1)*radius;clusterRadius=180+unit()*200;}
            const float angle=unit()*glm::two_pi<float>(),r=std::sqrt(unit())*clusterRadius;
            const auto point=i%10==0?centre+glm::vec2(unit()*2-1,unit()*2-1)*radius:cluster+glm::vec2(std::cos(angle),std::sin(angle))*r;
            const float x=point.x,z=point.y;
            const auto s=world.sample(x,z);if(!s.valid||s.kind!=SurfaceKind::Terrain||s.height<3||s.height>2350||s.normal.y<.70)continue;
            const auto species=treeSpecies(x,z,s.height);const bool arid=species==TreeSpecies::Acacia||(species==TreeSpecies::Palm&&x>45000);
            const float density=.5f+.28f*std::sin(x*.0012f+std::cos(z*.0018f)*2)+.22f*std::sin(z*.0021f+x*.0008f);
            if(density<(arid?.82f:.34f)||(s.height>1900&&unit()>.15f))continue;
            bool clear=false;for(const auto& a:regionAirports())if(std::abs(x-a.centre.x)<580&&std::abs(z-a.centre.y)<a.halfLength+220)clear=true;
            for(std::size_t t=0;t<regionTowns().size();++t){const auto q=glm::vec2(x,z)-regionTowns()[t];if(std::max(std::abs(q.x),std::abs(q.y))<settlementRadius(t)+90)clear=true;}
            if(clear||world.obstacle({x,s.height+.5,z},{x,s.height+3,z},1.2))continue;
            static const auto roads=regionHighway();for(std::size_t j=1;j<roads.size();++j){const auto p=glm::vec2(x,z),a=roads[j-1],d=roads[j]-a;const auto at=a+d*glm::clamp(glm::dot(p-a,d)/glm::dot(d,d),0.f,1.f);if(glm::length(at-p)<24)clear=true;}if(clear)continue;
            const float height=species==TreeSpecies::Acacia?5+unit()*5:species==TreeSpecies::Palm?9+unit()*10:8+unit()*15;
            glm::vec3 colour=species==TreeSpecies::Birch?glm::vec3(.20,.28,.075):species==TreeSpecies::SnowPine?glm::vec3(.16,.23,.21):species==TreeSpecies::Palm?glm::vec3(.17,.25,.095):glm::vec3(.09,.17,.055);
            colour*=.78f+unit()*.45f;
            auto& patch=batches[{static_cast<int>(std::floor(x/512)),static_cast<int>(std::floor(z/512))}];
            patch.trees[static_cast<int>(species)].push_back({{x,s.height-.15,z,height},{colour,unit()*glm::two_pi<float>()}});
            patch.minimum=glm::min(patch.minimum,glm::vec3(x-height*.4f,s.height,z-height*.4f));patch.maximum=glm::max(patch.maximum,glm::vec3(x+height*.4f,s.height+height*1.2f,z+height*.4f));++count_;
        }
    };
    if(terrain.expanded()){
        region({0,0},{15500,15500},180000);
        for(const auto& island:regionIslands())region(island.centre,island.radius*.92f,30000);
        // Alpine ridges adjoining the central land mass.
        region({-18000,-8000},{8500,6500},50000);
    }else region({0,0},{1900,1900},6500);
    for(auto& entry:batches)patches_.push_back(std::move(entry.second));
}
}
