#include "assets/ModelAsset.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <stdexcept>
#include <cmath>
namespace {void check(bool v,const char* m){if(!v)throw std::runtime_error(m);}void near(glm::vec3 a,glm::vec3 b){check(glm::length(a-b)<1e-4f,"Incorrect node/animation world transform");}}
int main(){try{
 const std::filesystem::path root=MODEL_FIXTURES,aircraft=AIRCRAFT_ASSETS;av::ModelCache cache;
 auto a=cache.load(root/"quad.gltf"),same=cache.load(root/"."/"quad.gltf"),b=cache.load(root/"quad.glb"),c=cache.load(root/"data_uri.gltf");check(a==same&&cache.loads()==3&&cache.hits()==1,"Canonical asset cache misses/reloads");check(a->triangles==2&&a->primitives.size()==1,"Primitive/index loading");
 check(a->images[0].encoded==b->images[0].encoded&&b->images[0].encoded==c->images[0].encoded,"External/embedded/data-URI image mismatch");
 for(const auto& v:a->primitives[0].vertices){check(std::abs(v.colour.r-1)<1e-6f&&std::abs(v.colour.a-1)<1e-6f,"Normalized vertex colour decoding");check(std::abs(v.normal.z-1)<1e-6f,"Generated normals or winding");check(v.uv.x>=0&&v.uv.x<=1&&v.uv.y>=0&&v.uv.y<=1,"Strided normalized UV decoding");}
 auto anim=cache.load(root/"animated.gltf");auto bind=av::modelWorldMatrices(*anim),pose=av::modelWorldMatrices(*anim,.5f,0),step=av::modelWorldMatrices(*anim,1.5f,1);near(bind[2][3],{1,1,0});near(pose[2][3],{1,2,0});near(step[2][3],{1,3,0});near(av::modelWorldMatrices(*anim)[2][3],{1,1,0});
 std::unordered_map<std::string,glm::mat4> delta;delta["pivot"]=glm::translate(glm::mat4(1),glm::vec3(0,0,2));near(av::modelWorldMatrices(*anim,0,-1,delta)[2][3],{1,1,2});check(anim->nodes[1].local[3].y==1,"Instance animation modified shared source");
 for(const char* bad:{"unsupported.gltf","escape.gltf","bad_sampler.gltf","bad_index.gltf","cycle.gltf","singular.gltf","truncated.glb","missing.gltf"}){bool rejected=false;try{cache.load(root/bad);}catch(...){rejected=true;}check(rejected,bad);}
 auto plane=cache.load(aircraft/"aircraft.glb"),external=cache.load(aircraft/"aircraft.gltf");check(plane->triangles==14240&&plane->nodes.size()==17,"Bundled model triangle/hierarchy inspection");near(plane->minimum,external->minimum);near(plane->maximum,external->maximum);check(std::abs(plane->minimum.y+1.095f)<.003f,"Model tyre ground-line calibration");check(plane->maximum.x-plane->minimum.x>8.7f&&plane->maximum.x-plane->minimum.x<8.9f,"Model metre scale");
 const auto before=av::modelWorldMatrices(*plane);delta.clear();delta["gear.left"]=glm::rotate(glm::mat4(1),1.f,glm::vec3(0,0,1));const auto after=av::modelWorldMatrices(*plane,0,-1,delta);int wheel=-1,body=-1;for(std::size_t i=0;i<plane->nodes.size();++i){if(plane->nodes[i].name=="wheel.left")wheel=static_cast<int>(i);if(plane->nodes[i].name=="fuselage")body=static_cast<int>(i);}check(wheel>=0&&glm::length(glm::vec3(before[wheel][3]-after[wheel][3]))>.2f,"Gear child does not follow inspected pivot");near(before[body][3],after[body][3]);
 std::cout<<"PASS: glTF/GLB, relative/base64/embedded buffers/images, strided normalized attributes, normals, hierarchy/matrix preservation, LINEAR/STEP animation, independent instances, canonical cache, malformed/unsupported fallback rejection, model scale and gear pivots\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
