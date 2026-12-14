#include "world/Terrain.hpp"
#include "world/Region.hpp"
#include "world/Features.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <array>
namespace av {
namespace {
float smooth(float a,float b,float x){float t=std::clamp((x-a)/(b-a),0.f,1.f);return t*t*(3-2*t);}
float hash(int x,int z,std::uint32_t seed){std::uint32_t h=static_cast<std::uint32_t>(x)*374761393u+static_cast<std::uint32_t>(z)*668265263u+seed*1442695041u;h=(h^(h>>13))*1274126177u;return static_cast<float>((h^(h>>16))&0x00ffffffu)/16777215.f;}
float noise(float x,float z,std::uint32_t seed){const int i=static_cast<int>(std::floor(x)),j=static_cast<int>(std::floor(z));const float u=smooth(0,1,x-i),v=smooth(0,1,z-j);return glm::mix(glm::mix(hash(i,j,seed),hash(i+1,j,seed),u),glm::mix(hash(i,j+1,seed),hash(i+1,j+1,seed),u),v);}
float gaussian(float x,float z,float cx,float cz,float width){const float a=(x-cx)/width,b=(z-cz)/width;return std::exp(-(a*a+b*b));}
}
float Terrain::generate(float x,float z)const{
    if(expanded()) {
        // A bounded archipelago with submerged outer edges, not a square mainland.
        const float theta=std::atan2(z+2500,x-1500);
        const float rx=(x-1500)/30000.f,rz=(z+2500)/25000.f;
        const float radius=std::sqrt(rx*rx+rz*rz)+.075f*std::sin(theta*5)+.045f*std::cos(theta*9)+(noise(x*.00012f,z*.00012f,seed_)-.5f)*.12f;
        const float land=1-smooth(.78f,1.f,radius);
        const float n=noise(x*.0005f,z*.0005f,seed_);
        const float detail=noise(x*.003f,z*.003f,seed_+13);
        float h=35+90*n+18*(detail-.5f);
        h+=75*(noise(x*.007f,z*.007f,seed_+31)-.5f)*gaussian(x,z,-4500,-5000,6500);
        h+=950*gaussian(x,z,-4500,-5000,3400)*(.55f+.65f*n);
        h+=650*gaussian(x,z,3800,-11000,2600)*(.7f+.4f*n);
        h+=450*gaussian(x,z,-9000,6500,3300);
        const float ridge=1-std::abs(2*noise(x*.0007f,z*.0007f,seed_+61)-1);
        h+=2350*gaussian(x,z,-14500,-9000,6500)*(.4f+.6f*ridge);
        h+=1800*gaussian(x,z,-16000,13000,5200)*(.4f+.6f*ridge);
        h+=2100*gaussian(x,z,17500,-16500,4800)*(.4f+.6f*ridge);
        h=glm::mix(-55.f,h,land);
        // Carve a river and its estuary into the actual collision/render heightfield.
        if(z> -17800&&land>.02f){
            const float width=85+85*smooth(-9000,20000,z);
            const float d=std::abs(x-static_cast<float>(riverCentre(z)));
            const float channel=(1-smooth(width,width+190,d))*smooth(-17800,-16400,z);
            h=glm::mix(h,seaLevel-10,channel);
        }
        const auto& lake=inlandLake();
        const float lx=(x-static_cast<float>(lake.centre.x))/1850,lz=(z-static_cast<float>(lake.centre.y))/1100;
        const float lr=std::sqrt(lx*lx+lz*lz)+(noise(x*.001f,z*.001f,seed_+43)-.5f)*.12f;
        const float basin=1-smooth(1.05f,2.2f,lr);
        const float lakeBed=static_cast<float>(lake.level-12)+90*smooth(.65f,1.9f,lr);
        h=glm::mix(h,lakeBed,basin);
        // Separate offshore islands; all lie well inside the submerged mesh perimeter.
        for(const auto& island:regionIslands()){
            const float dx=(x-island.centre.x)/island.radius.x,dz=(z-island.centre.y)/island.radius.y,r=std::sqrt(dx*dx+dz*dz);
            const float coast=r+(noise(x*.0005f,z*.0005f,seed_+7)-.5f)*.15f;
            const float ridges=.55f+.45f*(1-std::abs(2*noise(x*.00045f,z*.00045f,seed_+83)-1));
            float peak=island.height*std::pow(1-std::clamp(r,0.f,1.f),.7f)*ridges;
            if(island.centre.x>45000&&island.centre.y>0)
                peak=70+peak*.65f+22*std::sin(x*.002f+2*noise(x*.001f,z*.001f,seed_))*std::sin(z*.0006f);
            h=std::max(h,glm::mix(-55.f,peak,1-smooth(.76f,1.f,coast)));
        }
        return airportFlatten(x,z,h);
    }
    const float radius=std::sqrt((x/1.08f)*(x/1.08f)+z*z);
    const float envelope=1.f-smooth(850,1550,radius);
    float h=28*(1-smooth(500,1400,radius))-34*smooth(850,1600,radius);
    const float mountains=235*gaussian(x,z,-650,340,340)+310*gaussian(x,z,-180,-800,330)+62*gaussian(x,z,720,420,380);
    const float coarse=noise(x*.0028f,z*.0028f,seed_),detail=noise(x*.011f,z*.011f,seed_+13);
    h+=mountains*(.65f+.55f*coarse)*envelope+(detail-.5f)*18*envelope;
    // Every runway/apron vertex is flattened before any render/query is built.
    const float airport=std::max(std::abs(x)/105.f,std::abs(z)/365.f);
    return h*smooth(1.f,1.5f,airport);
}
Terrain::Terrain(int cells,float extent,std::uint32_t seed):cells_(cells),coreCells_(cells),outerCells_(extent>8192?160:0),extent_(extent>8192?196608.f:extent),coreExtent_(extent),seed_(seed){
    if(cells<8||cells>512||!std::isfinite(extent)||extent<100)throw std::invalid_argument("Invalid terrain resolution/extent");
    cells_+=outerCells_*2;const int n=cells_+1;
    axis_.resize(n);const float half=coreExtent_*.5f,step=spacing();
    for(int i=0;i<=coreCells_;++i)axis_[outerCells_+i]=i*step-half;
    if(outerCells_){const float curve=(extent_*.5f-half-step*outerCells_)/(outerCells_*outerCells_);
        for(int i=1;i<=outerCells_;++i){const float x=half+step*i+curve*i*i;axis_[outerCells_+coreCells_+i]=x;axis_[outerCells_-i]=-x;}}
    heights_.resize(static_cast<std::size_t>(n)*n);geometry_.vertices.reserve(heights_.size());geometry_.indices.reserve(static_cast<std::size_t>(cells_)*cells_*6);
    for(int z=0;z<=cells_;++z)for(int x=0;x<=cells_;++x)heights_[static_cast<std::size_t>(z)*n+x]=generate(axis_[x],axis_[z]);
    for(int z=0;z<=cells_;++z)for(int x=0;x<=cells_;++x){
        const int xa=std::max(0,x-1),xb=std::min(cells_,x+1),za=std::max(0,z-1),zb=std::min(cells_,z+1);
        const float dx=(at(xb,z)-at(xa,z))/(axis_[xb]-axis_[xa]),dz=(at(x,zb)-at(x,za))/(axis_[zb]-axis_[za]);
        const glm::vec3 p{axis_[x],at(x,z),axis_[z]};geometry_.vertices.push_back({p,glm::normalize(glm::vec3(-dx,1,-dz)),{p.x*.1f,p.z*.1f}});
    }
    for(int z=0;z<cells_;++z)for(int x=0;x<cells_;++x){const unsigned a=z*n+x,b=a+1,c=a+n,d=c+1;geometry_.indices.insert(geometry_.indices.end(),{a,c,b,b,c,d});}
}
TerrainSample Terrain::sample(float x,float z)const{
    if(!std::isfinite(x)||!std::isfinite(z))throw std::invalid_argument("Non-finite terrain query");
    const float half=extent_*.5f;const bool inside=x>=-half&&x<=half&&z>=-half&&z<=half;
    const float cx=std::clamp(x,-half,half),cz=std::clamp(z,-half,half);
    const int i=std::clamp(static_cast<int>(std::upper_bound(axis_.begin(),axis_.end(),cx)-axis_.begin())-1,0,cells_-1);
    const int j=std::clamp(static_cast<int>(std::upper_bound(axis_.begin(),axis_.end(),cz)-axis_.begin())-1,0,cells_-1);
    const float u=(cx-axis_[i])/(axis_[i+1]-axis_[i]),v=(cz-axis_[j])/(axis_[j+1]-axis_[j]);
    const auto index=[&](int ix,int iz){return static_cast<std::size_t>(iz)*(cells_+1)+ix;};
    const auto& a=geometry_.vertices[index(i,j)].position;const auto& b=geometry_.vertices[index(i+1,j)].position;
    const auto& c=geometry_.vertices[index(i,j+1)].position;const auto& d=geometry_.vertices[index(i+1,j+1)].position;
    // Difference form preserves a perfectly flat elevated runway exactly,
    // avoiding barycentric weight roundoff multiplied by its absolute altitude.
    if(u+v<=1)return {a.y+u*(b.y-a.y)+v*(c.y-a.y),glm::normalize(glm::cross(c-a,b-a)),inside};
    return {d.y+(1-v)*(b.y-d.y)+(1-u)*(c.y-d.y),glm::normalize(glm::cross(c-b,d-b)),inside};
}
std::vector<unsigned char> Terrain::navigationMap(int resolution)const{
    if(resolution<16||resolution>2048)throw std::invalid_argument("Invalid navigation map resolution");
    std::vector<unsigned char> pixels(static_cast<std::size_t>(resolution)*resolution*4);
    const glm::vec3 sun=glm::normalize(glm::vec3(-.55f,.75f,-.4f));
    for(int z=0;z<resolution;++z)for(int x=0;x<resolution;++x){
        const float wx=((x+.5f)/resolution-.5f)*extent_,wz=((z+.5f)/resolution-.5f)*extent_;
        const auto t=sample(wx,wz);const float h=t.height;
        const bool lake=expanded()&&lakeArea(wx,wz)&&h<inlandLake().level;
        glm::vec3 colour;
        if(h<seaLevel||lake)colour=glm::mix(glm::vec3(18,43,63),glm::vec3(42,99,113),smooth(-50,seaLevel,h));
        else{
            colour=glm::mix(glm::vec3(86,123,91),glm::vec3(149,135,108),smooth(100,1600,h));
            if(h<12)colour=glm::mix(glm::vec3(183,171,128),colour,smooth(seaLevel,12,h));
            if(wx>44000&&wz>8000&&wz<38000)colour=glm::mix(glm::vec3(183,152,96),glm::vec3(139,112,78),smooth(0,600,h));
            const float snowLine=wx< -45000&&wz< -27000?650:2100;
            colour=glm::mix(colour,glm::vec3(220,234,238),smooth(snowLine,snowLine+550,h));
            colour*=.68f+.4f*std::max(0.f,glm::dot(t.normal,sun));
            const float contour=std::fmod(std::max(h,0.f),250.f);
            if(h>250&&contour<12)colour*=.87f;
        }
        const auto at=(static_cast<std::size_t>(z)*resolution+x)*4;
        for(int c=0;c<3;++c)pixels[at+c]=static_cast<unsigned char>(std::clamp(colour[c],0.f,255.f));
        pixels[at+3]=255;
    }
    return pixels;
}
std::vector<unsigned char> makeRoadMask(int resolution,float extent){
    if(resolution<16||resolution>4096||extent<=0)throw std::invalid_argument("Invalid road mask");
    const std::vector<glm::vec2> path=extent>8192?regionHighway():std::vector<glm::vec2>{glm::vec2(50,40),{180,80},{300,130},{400,230},{540,300},{700,200},{820,80},{900,-80},{940,-240},{920,-450},{780,-650},{580,-750},{350,-650},{220,-480},{140,-320},{90,-120},{60,20}};
    std::vector<unsigned char> mask(static_cast<std::size_t>(resolution)*resolution*4,0);const float pixel=extent/resolution,half=extent*.5f,roadWidth=extent>8192?12.f:4.5f;
    std::vector<std::pair<glm::vec2,glm::vec2>> segments;
    for(std::size_t s=1;s<path.size();++s)segments.push_back({path[s-1],path[s]});
    // Local settlement streets are analytic in the terrain shader. This atlas
    // only stores highways, so narrow village lanes do not blur into building plots.
    for(const auto& segment:segments){
        const auto a=segment.first,b=segment.second,ab=b-a;const float length2=glm::dot(ab,ab),pad=roadWidth+pixel;
        const int x0=std::max(0,static_cast<int>((std::min(a.x,b.x)-pad+half)/pixel)),x1=std::min(resolution-1,static_cast<int>((std::max(a.x,b.x)+pad+half)/pixel));
        const int z0=std::max(0,static_cast<int>((std::min(a.y,b.y)-pad+half)/pixel)),z1=std::min(resolution-1,static_cast<int>((std::max(a.y,b.y)+pad+half)/pixel));
        for(int z=z0;z<=z1;++z)for(int x=x0;x<=x1;++x){
            const glm::vec2 p{(x+.5f)*pixel-half,(z+.5f)*pixel-half};const float t=std::clamp(glm::dot(p-a,ab)/length2,0.f,1.f);const float distance=glm::length(p-a-t*ab);
            const unsigned char value=static_cast<unsigned char>((1-smooth(roadWidth-pixel*.5f,roadWidth+pixel*.5f,distance))*255);
            auto& target=mask[(static_cast<std::size_t>(z)*resolution+x)*4];target=std::max(target,value);
        }
    }
    return mask;
}
}
