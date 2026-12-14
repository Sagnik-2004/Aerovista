#include "world/SceneryLayout.hpp"
#include "world/Region.hpp"
#include <array>
#include <random>
namespace av {
std::vector<SceneryBuilding> worldBuildings(const Terrain& terrain){
    if(!terrain.expanded())return {};
    std::mt19937 random(47);std::vector<SceneryBuilding> buildings;buildings.reserve(20000);
    const std::array<glm::vec3,12> walls={glm::vec3(.73,.68,.54),{.64,.45,.30},{.68,.72,.69},{.83,.77,.61},{.49,.58,.64},{.71,.53,.44},{.72,.67,.58},{.57,.62,.49},{.81,.71,.51},{.59,.52,.48},{.74,.74,.69},{.49,.56,.59}};
    const std::array<glm::vec3,6> roofs={glm::vec3(.25,.16,.11),{.32,.23,.17},{.19,.23,.25},{.35,.17,.10},{.24,.29,.25},{.37,.32,.23}};
    auto box=[&](glm::vec3 p,glm::vec3 half,glm::vec3 colour,bool detail=false,bool roof=false){buildings.push_back({p,half,colour,detail,roof});};
    for(std::size_t town=0;town<regionTowns().size();++town){
        const auto kind=settlementKind(town);const float radius=settlementRadius(town),street=settlementStreet(town);const int size=static_cast<int>(radius/35);
        for(int iz=-size;iz<=size;++iz)for(int ix=-size;ix<=size;++ix){
            const auto q=glm::vec2(ix*35.f,iz*35.f);
            if(std::abs(std::remainder(q.x,street))<19||std::abs(std::remainder(q.y,street))<19)continue;
            if(random()%100<(kind==SettlementKind::Village?54:kind==SettlementKind::Town?23:12))continue;
            const float x=regionTowns()[town].x+q.x,z=regionTowns()[town].y+q.y;
            const auto h=terrain.sample(x,z);if(h.height<2||h.normal.y<.88)continue;
            bool airport=false;for(const auto& a:regionAirports())if(std::abs(x-a.centre.x)<500&&std::abs(z-a.centre.y)<a.halfLength+180)airport=true;if(airport)continue;
            const float core=1-glm::clamp(glm::length(q)/(radius*.8f),0.f,1.f);
            float height=kind==SettlementKind::City?12+(random()%15)*3.f:kind==SettlementKind::Town?7+(random()%5)*3.f:4+(random()%3)*1.6f;
            if(kind==SettlementKind::City&&core>.25&&random()%4==0)height=60+core*150+random()%85;
            for(const auto& a:regionAirports()){const float along=std::abs(z-a.centre.y),cross=std::abs(x-a.centre.x);if(cross<350+std::max(0.f,along-float(a.halfLength))*.035f&&along<a.halfLength+4500){const float limit=a.elevation+std::max(0.f,along-float(a.halfLength))*.045f-12; height=std::min(height,limit-h.height-4);}}
            if(height<4)continue;
            const bool house=height<13;const float sx=house?7+random()%4:10+random()%4,sz=house?7+random()%4:10+random()%4;
            const auto colour=walls[random()%walls.size()]*(.88f+(random()%20)*.01f);
            box({x,h.height+height*.5f-4,z},{sx,height*.5f+4,sz},colour);
            if(house){
                const auto roof=roofs[random()%roofs.size()];box({x,h.height+height+1.8f,z},{sx+.6f,1.8f,sz+.6f},roof,false,true);
                box({x+sx*.5f,h.height+height+2.4f,z+2},{.5f,1.4f,.6f},{.32,.27,.23},true);
                box({x-sx*.45f,h.height+.8f,z-sz-1.5f},{sx*.45f,.8f,2.1f},colour*.8f,true);
                if(kind==SettlementKind::Village)box({x+sx+4,h.height+1.8f,z+2},{2.8f,1.8f,4.5f},colour*.75f,true);
            }else{
                box({x,h.height+height+.35f,z},{sx+.25f,.35f,sz+.25f},{.22f,.25f,.26f},true);
                box({x+sx*.3f,h.height+height+1.1f,z},{1.7f,.8f,2.3f},{.43f,.45f,.44f},true);
                if(height>65){box({x,h.height+height+4,z},{sx*.72f,4,sz*.72f},colour*.8f);box({x,h.height+height+12,z},{.22f,4,.22f},{.43f,.47f,.49f},true);}
            }
        }
        // Deliberate twin landmarks rather than a random pair of equal boxes.
        if(kind==SettlementKind::City){const auto c=regionTowns()[town]+glm::vec2(52,52);const float height=town==0?270.f:235.f;
            for(float side:{-1.f,1.f}){const float x=c.x+side*21,z=c.y;const auto ground=terrain.sample(x,z);
                box({x,ground.height+height*.5f,z},{13,height*.5f,16},{.40f,.49f,.54f});
                box({x,ground.height+height+6,z},{9,6,12},{.27f,.34f,.38f});box({x,ground.height+height+25,z},{.4f,13,.4f},{.63f,.65f,.64f},true);
            }
        }
    }
    // Hamlets and farms along routes, including remote islands, with small
    // connected groups rather than isolated buildings sprinkled on mountains.
    for(int cluster=0;cluster<220;++cluster){const auto town=regionTowns()[cluster%regionTowns().size()];const float angle=(random()%6283)*.001f,r=750+random()%2600;
        const auto c=town+glm::vec2(std::cos(angle),std::sin(angle))*r;
        for(int j=0;j<4;++j){const float x=c.x+(j%2)*45,z=c.y+(j/2)*50;const auto h=terrain.sample(x,z);if(h.height<3||h.normal.y<.95||h.height>1600)continue;
            bool airport=false;for(const auto& a:regionAirports())if(std::abs(x-a.centre.x)<550&&std::abs(z-a.centre.y)<a.halfLength+300)airport=true;if(airport)continue;
            const auto colour=walls[random()%walls.size()];box({x,h.height+3,z},{9,3,7},colour);box({x,h.height+7,z},{9.5f,1.2f,7.5f},roofs[random()%roofs.size()],false,true);
        }
    }
    return buildings;
}
}
