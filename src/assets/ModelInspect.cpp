#include "assets/ModelAsset.hpp"
#include <iostream>
int main(int argc,char** argv){try{if(argc!=2){std::cout<<"Usage: aerovista_model_inspect FILE.gltf|FILE.glb\n";return argc==1?0:1;}av::ModelCache cache;auto model=cache.load(argv[1]);auto again=cache.load(std::filesystem::path(argv[1]).parent_path()/"."/std::filesystem::path(argv[1]).filename());const auto world=av::modelWorldMatrices(*model);
std::cout<<"MODEL "<<model->path<<"\ntriangles="<<model->triangles<<" primitives="<<model->primitives.size()<<" materials="<<model->materials.size()<<" images="<<model->images.size()<<" nodes="<<model->nodes.size()<<" clips="<<model->animations.size()<<"\n";
std::cout<<"bounds min "<<model->minimum.x<<' '<<model->minimum.y<<' '<<model->minimum.z<<" max "<<model->maximum.x<<' '<<model->maximum.y<<' '<<model->maximum.z<<"\n";
for(std::size_t i=0;i<model->nodes.size();++i){const auto& n=model->nodes[i];std::cout<<i<<" parent="<<n.parent<<" name="<<n.name<<" primitives="<<n.primitives.size()<<" pivot="<<world[i][3].x<<','<<world[i][3].y<<','<<world[i][3].z<<'\n';}
for(const auto& warning:model->warnings)std::cout<<"NOTE "<<warning<<'\n';std::cout<<"cache loads="<<cache.loads()<<" hits="<<cache.hits()<<" same_asset="<<(again==model)<<'\n';return 0;}catch(const std::exception& e){std::cerr<<"Model inspection: "<<e.what()<<'\n';return 1;}}
