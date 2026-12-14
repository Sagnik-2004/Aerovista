#include "render/AircraftLOD.hpp"
#include "render/ImageFilter.hpp"
#include <stb_image.h>
#include <glm/gtc/matrix_transform.hpp>
#include <set>
#include <map>
#include <array>
#include <algorithm>
namespace av {
Geometry parkedAircraftLOD(const ModelAsset& asset,float cell){
    Geometry out;const auto world=modelWorldMatrices(asset);
    struct Image{int w=0,h=0;std::vector<unsigned char> rgba;};std::map<int,Image> images;
    const auto colour=[&](const ModelMaterial& m,glm::vec2 uv){glm::vec3 result(m.baseColour);
        const bool glass=m.alpha==ModelAlpha::Blend||m.name.find("Glass")!=std::string::npos||m.name.find("windows")!=std::string::npos;
        if(glass)return glm::vec3(.072f,.047f,-1.019f); // dim warm cabin panes at night
        if(m.texture<0)return result;
        const auto& texture=asset.textures[m.texture];const int id=texture.image;
        if(!images.count(id)){const auto& im=asset.images[id];Image small;int w=0,h=0,c=0;stbi_set_flip_vertically_on_load(0);
            if(auto* pixels=stbi_load_from_memory(im.encoded.data(),static_cast<int>(im.encoded.size()),&w,&h,&c,4)){
                small.w=std::min(w,64);small.h=std::min(h,64);small.rgba=filterImage(pixels,w,h,small.w,small.h,true);stbi_image_free(pixels);
            }images.emplace(id,std::move(small));
        }
        const auto& im=images.at(id);if(im.rgba.empty())return result;
        const auto wrap=[](float value,int mode){return mode==10497?value-std::floor(value):glm::clamp(value,0.f,1.f);};
        const int x=std::clamp(int(wrap(uv.x,texture.sampler.wrapS)*im.w),0,im.w-1),y=std::clamp(int(wrap(uv.y,texture.sampler.wrapT)*im.h),0,im.h-1);const auto at=(y*im.w+x)*4;
        for(int k=0;k<3;++k){float s=im.rgba[at+k]/255.f;result[k]*=s<=.04045f?s/12.92f:std::pow((s+.055f)/1.055f,2.4f);}return result;
    };
    std::set<std::array<int,9>> triangles;
    for(std::size_t n=0;n<asset.nodes.size();++n)for(int primitive:asset.nodes[n].primitives){const auto& p=asset.primitives[primitive];const ModelMaterial fallback;const auto& material=p.material>=0?asset.materials[p.material]:fallback;
        const auto normal=glm::transpose(glm::inverse(glm::mat3(world[n])));
        for(std::size_t i=0;i+2<p.indices.size();i+=3){std::array<Vertex,3> v;std::array<std::array<int,3>,3> q;
            for(int k=0;k<3;++k){const auto& source=p.vertices[p.indices[i+k]];const auto position=glm::vec3(world[n]*glm::vec4(source.position,1));for(int a=0;a<3;++a)q[k][a]=int(std::round(position[a]/cell));
                v[k]={glm::vec3(q[k][0],q[k][1],q[k][2])*cell,glm::normalize(normal*source.normal),source.uv,colour(material,source.uv)};}
            if(q[0]==q[1]||q[1]==q[2]||q[0]==q[2]||glm::length(glm::cross(v[1].position-v[0].position,v[2].position-v[0].position))<1e-7f)continue;
            std::sort(q.begin(),q.end());std::array<int,9> key;for(int k=0;k<3;++k)for(int a=0;a<3;++a)key[k*3+a]=q[k][a];if(!triangles.insert(key).second)continue;
            const auto base=static_cast<unsigned>(out.vertices.size());out.vertices.insert(out.vertices.end(),v.begin(),v.end());out.indices.insert(out.indices.end(),{base,base+1,base+2});
        }
    }
    return out;
}
}
