#include "world/Features.hpp"
#include <algorithm>
namespace av {
std::vector<BridgeDefinition> prepareBridges(const Terrain& terrain){
    if(!terrain.expanded())return {};
    std::vector<BridgeDefinition> result;
    for(double z:{-2200.,7500.}){
        BridgeDefinition b;b.centre={riverCentre(z),z};
        const double left=terrain.sample(b.centre.x-b.halfSpan,z).height,right=terrain.sample(b.centre.x+b.halfSpan,z).height;
        b.level=std::max(left,right)+8;
        b.leftHeight=terrain.sample(b.centre.x-b.halfSpan-b.ramp,z).height+.15;
        b.rightHeight=terrain.sample(b.centre.x+b.halfSpan+b.ramp,z).height+.15;
        result.push_back(b);
    }
    return result;
}
bool bridgeSurface(const BridgeDefinition& b,double x,double z,double& height,glm::dvec3& normal){
    const double dx=x-b.centre.x;
    if(std::abs(z-b.centre.y)>b.halfWidth||std::abs(dx)>b.halfSpan+b.ramp)return false;
    double slope=0;height=b.level;
    if(dx < -b.halfSpan){const double t=(dx+b.halfSpan+b.ramp)/b.ramp;height=glm::mix(b.leftHeight,b.level,t);slope=(b.level-b.leftHeight)/b.ramp;}
    else if(dx > b.halfSpan){const double t=(dx-b.halfSpan)/b.ramp;height=glm::mix(b.level,b.rightHeight,t);slope=(b.rightHeight-b.level)/b.ramp;}
    normal=glm::normalize(glm::dvec3(-slope,1,0));return true;
}
std::vector<RegionBox> bridgeObstacles(const BridgeDefinition& b){
    std::vector<RegionBox> boxes;
    boxes.push_back({{b.centre.x,b.level-1.2,b.centre.y},{b.halfSpan,1.2,b.halfWidth}});
    for(double x:{-220.,220.})for(double z:{-b.halfWidth,b.halfWidth}){
        boxes.push_back({{b.centre.x+x,(b.level-8)*.5,b.centre.y+z},{3,(b.level+8)*.5,3}});
        boxes.push_back({{b.centre.x+x,b.level+25,b.centre.y+z},{2,25,2}});
    }
    return boxes;
}
}
