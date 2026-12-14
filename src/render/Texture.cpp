#include "render/Texture.hpp"
#include "render/ImageFilter.hpp"
#include "core/Log.hpp"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_MAX_DIMENSIONS 8192
#include <stb_image.h>
#include <algorithm>
#include <stdexcept>
#include <cstring>
namespace av {
Texture::Texture(const std::vector<unsigned char>& rgba,int width,int height,bool srgb,bool repeat,float anisotropy,bool redOnly):width_(width),height_(height){
    if(width<=0||height<=0||rgba.size()!=static_cast<std::size_t>(width)*height*4)throw std::invalid_argument("Invalid RGBA texture data");
    glGenTextures(1,&id_);glBindTexture(GL_TEXTURE_2D,id_);
    glTexImage2D(GL_TEXTURE_2D,0,redOnly?GL_R8:srgb?GL_SRGB8_ALPHA8:GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    // Optional extension: use modest anisotropy without requiring it for GL 3.3.
    GLint count=0;glGetIntegerv(GL_NUM_EXTENSIONS,&count);
    for(GLint i=0;anisotropy>1&&i<count;++i){
        const auto* name=reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS,i));
        if(std::strcmp(name,"GL_EXT_texture_filter_anisotropic")==0||std::strcmp(name,"GL_ARB_texture_filter_anisotropic")==0){
            constexpr GLenum maximum=0x84FF,parameter=0x84FE;GLfloat supported=1;glGetFloatv(maximum,&supported);
            glTexParameterf(GL_TEXTURE_2D,parameter,std::min(anisotropy,supported));break;
        }
    }
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,repeat?GL_REPEAT:GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,repeat?GL_REPEAT:GL_CLAMP_TO_EDGE);
}
Texture::~Texture(){if(id_)glDeleteTextures(1,&id_);}
void Texture::bind(int unit)const{glActiveTexture(GL_TEXTURE0+unit);glBindTexture(GL_TEXTURE_2D,id_);}
std::shared_ptr<Texture> TextureCache::load(const std::filesystem::path& path,bool srgb){
    const auto key=std::filesystem::absolute(path).lexically_normal().string()+(srgb?"|srgb":"|linear");
    if(auto it=textures_.find(key);it!=textures_.end())return it->second;
    int width=0,height=0,channels=0;unsigned char* pixels=nullptr;
    if(stbi_info(path.string().c_str(),&width,&height,&channels)&&width<=4096&&height<=4096){stbi_set_flip_vertically_on_load(1);pixels=stbi_load(path.string().c_str(),&width,&height,&channels,4);}
    std::vector<unsigned char> rgba;int w=2,h=2;
    if(pixels){
        const float scale=std::min(1.f,static_cast<float>(cap_)/std::max(width,height));w=std::max(1,static_cast<int>(width*scale));h=std::max(1,static_cast<int>(height*scale));rgba.resize(static_cast<std::size_t>(w)*h*4);
        rgba=filterImage(pixels,width,height,w,h,srgb);
        stbi_image_free(pixels);log::info("Texture loaded: "+path.filename().string()+" "+std::to_string(w)+"x"+std::to_string(h)+(srgb?" sRGB":" linear"));
    }else{rgba={180,180,180,255,70,70,70,255,70,70,70,255,180,180,180,255};log::warn("Texture missing/invalid/oversized: "+path.string()+"; using visible checker fallback");}
    auto texture=std::make_shared<Texture>(rgba,w,h,srgb,true,anisotropy_);textures_.emplace(key,texture);return texture;
}
}
