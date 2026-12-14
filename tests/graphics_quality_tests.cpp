#include "render/AdaptiveQuality.hpp"
#include "render/ImageFilter.hpp"
#include "world/Grass.hpp"
#include "world/Weather.hpp"
#include "assets/ModelAsset.hpp"
#include <iostream>
#include <stdexcept>
namespace {void check(bool v,const char* message){if(!v)throw std::runtime_error(message);}}
int main(){try{
    av::AdaptiveQuality adaptive;adaptive.reset(false,1);
    float scale=1;for(int i=0;i<600;++i)scale=adaptive.update(40,.0166667);
    check(scale>=.65f&&scale<.8f,"Slow GPU does not lower resolution within its quality floor");
    for(int i=0;i<4000;++i)scale=adaptive.update(7,.0166667);check(scale>.99f,"Fast GPU does not recover native resolution");
    adaptive.reset(true,.6f);for(int i=0;i<600;++i)scale=adaptive.update(160,.0166667);check(std::abs(scale-.5f)<.0001,"Software adaptation ignores its lower bound");
    const float unchanged=adaptive.update(-1,.016);check(scale==unchanged,"Invalid timing changes resolution");
    const unsigned char checker[]={0,0,0,255,255,255,255,255,255,255,255,255,0,0,0,255};
    const auto linear=av::filterImage(checker,2,2,1,1,false),srgb=av::filterImage(checker,2,2,1,1,true);
    check(linear[0]==128&&srgb[0]>185&&srgb[0]<190&&srgb[3]==255,"Texture downsampling aliases or averages colour in gamma space");
    auto weather=av::WeatherSettings::preset("rain");weather.wind={0,0,0};weather.gusts=weather.turbulence=0;
    std::vector<av::SmokeSprite> a,b;av::RainView view;view.splashes=false;
    av::appendRain(weather,12345.25,{0,5,0},{0,0,0},{0,0,0},16,a,view);
    av::appendRain(weather,12345.25,{0,5.001f,0},{0,0,0},{0,0,0},16,b,view);
    check(!a.empty()&&a.size()<=512&&a.size()==b.size(),"Layered rain budget is not bounded");
    for(std::size_t i=0;i<a.size();++i){check(glm::length(a[i].position-b[i].position)<.0001,"Rain jumps with camera altitude");check(a[i].radius<.006&&a[i].streak.y<0,"Rain drops have unrealistic size or direction");}
    b.clear();view.cameraVelocity={50,0,0};av::appendRain(weather,12345.25,{0,5,0},{0,0,0},{0,0,0},16,b,view);
    check(b[0].streak.x<-.8f,"Rain does not respond to aircraft/camera velocity");
    av::Terrain terrain(256,32768);av::SurfaceWorld world(&terrain);view={};view.world=&world;
    a.clear();av::appendRain(weather,3,{160,5,22},{0,0,0},{0,0,0},16,a,view);
    for(const auto& drop:a)check(drop.position.y>=20.59f,"Rain or ripples appear underneath the hangar roof");
    av::GrassField grass(terrain);check(grass.eligible(34,900),"Airfield verge has no grass");
    check(!grass.eligible(0,900)&&!grass.eligible(86,900)&&!grass.eligible(160,22),"Grass covers runway, taxiway or apron");
    check(!grass.eligible(53034,23400)&&!grass.eligible(-57966,-44100),"Grass covers desert or alpine snow");
    std::vector<av::GrassInstance> instances,replay;grass.nearby({34,2,900},40,700,instances);grass.nearby({34,2,900},40,700,replay);
    check(instances.size()>100&&instances.size()<=700&&grass.cachedTiles()<=169,"Grass streaming is empty or unbounded");
    check(instances.size()==replay.size(),"Grass changes density without camera movement");
    for(std::size_t i=0;i<instances.size();++i){const auto& p=instances[i];check(p.placement==replay[i].placement,"Grass slides with repeated sampling");
        const auto surface=world.sample(p.placement.x,p.placement.z);check(std::abs(p.placement.y+.008f-surface.height)<.001,"Grass roots do not meet terrain");check(std::abs(glm::length(glm::vec3(p.orientation))-1)<.001,"Grass ignores terrain normal");}
    av::ModelCache cache;const auto asset=cache.load(std::filesystem::path(GRAPHICS_ROOT)/"assets/models/grass/meadow.gltf");
    check(asset->primitives.size()==2&&asset->triangles>90&&asset->maximum.y>.4f,"Actual 3D grass assets are missing");
    std::cout<<"PASS: adaptive resolution, linear-light image filtering, continuous layered rain, velocity streaks, roof shelter, deterministic grass and terrain/road/biome exclusions\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
