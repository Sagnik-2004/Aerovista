#pragma once
#include <glad/gl.h>
#include <filesystem>
#include <memory>
#include <unordered_map>
#include <vector>
namespace av {
class Texture {
public:
    Texture(const std::vector<unsigned char>& rgba,int width,int height,bool srgb,bool repeat=true,float anisotropy=4.f,bool redOnly=false);
    ~Texture();
    Texture(const Texture&)=delete;Texture& operator=(const Texture&)=delete;
    void bind(int unit)const;
    int width()const{return width_;}int height()const{return height_;}
    GLuint id()const{return id_;}
private:
    GLuint id_=0;int width_,height_;
};
class TextureCache {
public:
    explicit TextureCache(int cap=1024,float anisotropy=4):cap_(cap),anisotropy_(anisotropy){}
    std::shared_ptr<Texture> load(const std::filesystem::path& path,bool srgb=true);
    std::size_t size()const{return textures_.size();}
private:
    int cap_;float anisotropy_;
    std::unordered_map<std::string,std::shared_ptr<Texture>> textures_;
};
}
