#include "flight/Aircraft.hpp"
#include "render/Renderer.hpp"
namespace av {
void Aircraft::draw(Renderer& renderer,bool cockpit)const{for(const auto& part:visuals_)if(part.visibility&(cockpit?2:1))renderer.drawPainted(part.shape,scene_.node(part.node).world,part.colour);}
}
