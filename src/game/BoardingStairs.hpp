#pragma once
#include "scene/Transform.hpp"
#include "world/Surface.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
namespace av {
struct BoardingBody {glm::vec3 centre,half;};
// The walking treads, vehicle colliders and renderer share this physical layout.
struct BoardingStairs {
    static constexpr int steps=16;
    static constexpr float bottomX=-9.5f,topX=-3.35f,doorX=-1.84f,doorZ=-14.57049f,doorSill=.110152f,halfWidth=.48f;
    glm::mat4 root{1},inverse{1};float height=3;bool valid=false;
    static int stepCount(float h){return std::max(steps,int(std::ceil(h/.20f)));}
    static float run(float h){return std::max(topX-bottomX,stepCount(h)*.26f);}
    static float lowerX(float h){return topX-run(h);}
    static float truckX(float h){return lowerX(h)+run(h)*.65f;}
    static std::array<BoardingBody,4> vehicleBodies(float h){const float x=truckX(h),r=run(h);return {{{{x,.48f,doorZ},{r*.32f,.20f,1.05f}},{{x,.25f,doorZ},{r*.34f,.09f,.95f}},{{x-.8f,1.03f,doorZ-1.4f},{1.2f,.52f,.63f}},{{x-.8f,1.69f,doorZ-1.4f},{.95f,.15f,.66f}}}};}
    glm::vec3 point(glm::vec3 p)const{return glm::vec3(root*glm::vec4(p,1));}
    glm::vec3 local(glm::vec3 p)const{return glm::vec3(inverse*glm::vec4(p,1));}
    glm::vec3 bottom()const{return point({lowerX(height)-.65f,0,doorZ});}
    glm::vec3 firstTread()const{return point({lowerX(height)+run(height)/stepCount(height)*.3f,height/stepCount(height),doorZ});}
    glm::vec3 upper()const{return point({topX,height,doorZ});}
    glm::vec3 platform()const{return point({doorX-.38f,height,doorZ});}
    glm::vec3 threshold()const{return point({doorX,height,doorZ});}
    bool surface(glm::vec3 world,float& y)const{
        if(!valid)return false;
        const auto p=local(world);
        if(p.x<lowerX(height)||p.x>doorX||std::abs(p.z-doorZ)>halfWidth)return false;
        const float t=std::clamp((p.x-lowerX(height))/run(height),0.f,1.f);
        const int n=stepCount(height),step=std::clamp(int(std::floor(t*n))+1,1,n);
        y=point({p.x,height*step/n,p.z}).y;return true;
    }
    bool vehicleObstacle(glm::vec3 worldFeet)const{
        if(!valid)return false;
        const auto p=local(worldFeet);float support=0;const bool onTread=surface(worldFeet,support)&&std::abs(worldFeet.y-support)<.24f;
        const auto bodies=vehicleBodies(height);
        for(std::size_t i=0;i<bodies.size();++i){if(i<2&&onTread)continue;const auto& b=bodies[i];
            if(std::abs(p.x-b.centre.x)<b.half.x+.28f&&std::abs(p.z-b.centre.z)<b.half.z+.28f&&p.y<b.centre.y+b.half.y&&p.y+1.75f>b.centre.y-b.half.y)return true;
        }return false;
    }
    bool blocksStep(glm::vec3 from,glm::vec3 to)const{
        float tread=0;if(surface(to,tread)){
            if(tread-from.y>.23f||from.y-tread>.25f)return true;
            // A walking capsule stays between the rails while above the apron.
            if(tread>point({0,.20f,0}).y&&std::abs(local(to).z-doorZ)>halfWidth-.27f)return true;
            to.y=tread;
        }
        return vehicleObstacle(to);
    }
};
inline BoardingStairs boardingStairs(const Transform& aircraft,const SurfaceWorld& world,glm::vec3 door={BoardingStairs::doorX,BoardingStairs::doorSill,BoardingStairs::doorZ}){
    BoardingStairs stairs;const auto forward=aircraft.rotation*glm::vec3(0,0,-1);const float yaw=std::atan2(-forward.x,-forward.z);
    const auto floor=world.sample(aircraft.position.x,aircraft.position.z);if(!floor.valid||floor.kind==SurfaceKind::Water)return stairs;
    const auto rotation=glm::angleAxis(yaw,glm::vec3(0,1,0));const auto sill=aircraft.position+aircraft.rotation*(door*aircraft.scale);
    auto origin=sill-rotation*glm::vec3(BoardingStairs::doorX,0,BoardingStairs::doorZ);origin.y=float(floor.height);
    stairs.root=glm::translate(glm::mat4(1),origin)*glm::mat4_cast(rotation);stairs.inverse=glm::inverse(stairs.root);stairs.height=sill.y-float(floor.height);
    stairs.valid=stairs.height>1.5f&&stairs.height<9.f&&std::abs((aircraft.rotation*glm::vec3(0,1,0)).y)>.98f;
    if(stairs.valid){const auto bottom=stairs.bottom();const auto ground=world.sample(bottom.x,bottom.z);stairs.valid=ground.valid&&ground.kind!=SurfaceKind::Water&&std::abs(ground.height-floor.height)<.3;}
    return stairs;
}
BoardingStairs fleetBoardingStairs(int index,const Transform& aircraft,const SurfaceWorld& world);
std::vector<BoardingStairs> nearbyBoardingStairs(glm::vec3 feet,const Transform& active,const SurfaceWorld& world,int index,int homeAirport);
}
