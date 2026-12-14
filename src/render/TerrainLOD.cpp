#include "render/TerrainLOD.hpp"
#include <algorithm>
#include <stdexcept>
namespace av {
Geometry terrainChunkLOD(const Geometry& source,int width,int height,int step){
 if(width<1||height<1||step<2||source.vertices.size()!=std::size_t((width+1)*(height+1)))throw std::invalid_argument("Invalid terrain LOD grid");
 Geometry out;out.vertices=source.vertices;const auto index=[&](int x,int z){return unsigned(z*(width+1)+x);};
 for(int z=0;z<height;z+=step)for(int x=0;x<width;x+=step){const int sx=std::min(step,width-x),sz=std::min(step,height-z);std::vector<unsigned> ring;
  for(int k=0;k<sx;k+=z==0?1:sx)ring.push_back(index(x+k,z));
  for(int k=0;k<sz;k+=x+sx==width?1:sz)ring.push_back(index(x+sx,z+k));
  for(int k=0;k<sx;k+=z+sz==height?1:sx)ring.push_back(index(x+sx-k,z+sz));
  for(int k=0;k<sz;k+=x==0?1:sz)ring.push_back(index(x,z+sz-k));
  auto centre=source.vertices[index(x+sx/2,z+sz/2)];
  if(sx<2||sz<2){const auto& a=source.vertices[index(x,z)];const auto& b=source.vertices[index(x+sx,z)];const auto& c=source.vertices[index(x,z+sz)];const auto& d=source.vertices[index(x+sx,z+sz)];centre.position=(a.position+b.position+c.position+d.position)*.25f;centre.normal=glm::normalize(a.normal+b.normal+c.normal+d.normal);centre.uv=(a.uv+b.uv+c.uv+d.uv)*.25f;}
  const auto at=unsigned(out.vertices.size());out.vertices.push_back(centre);
  for(std::size_t k=0;k<ring.size();++k)out.indices.insert(out.indices.end(),{at,ring[(k+1)%ring.size()],ring[k]});
 }
 return out;
}
}
