#pragma once
#include "world/Terrain.hpp"
#include <glm/glm.hpp>
#include "world/Region.hpp"
#include "world/Features.hpp"
#include <limits>
#include <glm/gtc/quaternion.hpp>
#include <map>
namespace av {
enum class SurfaceKind {Terrain,Runway,Apron,Water,Bridge};
struct ObstacleHit {glm::dvec3 point{0},normal{0,1,0},centre{0},half{0};double fraction=1;bool light=false;};
// Local aircraft volumes used only for swept light-fixture contacts.
struct LightContactHull {glm::dvec3 centre,half;bool tyre=false;};
struct Surface {double height=0;glm::dvec3 normal{0,1,0};SurfaceKind kind=SurfaceKind::Terrain;bool valid=false;};
// Same heightfield as the selected render preset, plus actual airport top planes.
class SurfaceWorld {
public:
    explicit SurfaceWorld(const Terrain* terrain=nullptr);
    bool expanded()const{return terrain_&&terrain_->expanded();}
    Surface sample(double x,double z,double maxDeckHeight=std::numeric_limits<double>::infinity())const;
    bool obstacle(glm::dvec3 from,glm::dvec3 to,double radius=.12)const;
    bool trace(glm::dvec3 from,glm::dvec3 to,double radius,ObstacleHit& hit)const;
    bool traceLights(glm::dvec3 from,glm::dvec3 to,glm::dquat rotation,const LightContactHull* hull,std::size_t count,ObstacleHit& hit)const;
    void breach(glm::vec3 point,float radius)const{breach_={point,radius};}
    void clearDamage()const{breach_=glm::vec4(0);}
    static bool onRunway(double x,double z){return std::abs(x)<=11&&std::abs(z)<=260;}
private:
    mutable glm::vec4 breach_{0};
    const Terrain* terrain_;
    std::vector<RegionBox> boxes_;
    std::vector<BridgeDefinition> bridges_;
    std::map<std::pair<int,int>,std::vector<std::size_t>> cells_;
};
}
