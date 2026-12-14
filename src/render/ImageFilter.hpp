#pragma once
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
namespace av {
// Area filtering before mip generation prevents aliasing baked into downsized
// cockpit, clothing and aircraft textures. Colour is averaged in linear light.
inline std::vector<unsigned char> filterImage(const unsigned char* pixels,int width,int height,int w,int h,bool srgb){
    if(w==width&&h==height)return {pixels,pixels+static_cast<std::size_t>(w)*h*4};
    std::array<float,256> linear{};for(int i=0;i<256;++i){const float x=i/255.f;linear[i]=srgb?(x<=.04045f?x/12.92f:std::pow((x+.055f)/1.055f,2.4f)):x;}
    std::array<unsigned char,4097> display{};
    for(int i=0;i<=4096;++i){const float x=i/4096.f;const float c=srgb?(x<=.0031308f?12.92f*x:1.055f*std::pow(x,1/2.4f)-.055f):x;display[i]=static_cast<unsigned char>(std::clamp(std::round(c*255),0.f,255.f));}
    std::vector<unsigned char> out(static_cast<std::size_t>(w)*h*4);
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){
        const int x0=x*width/w,x1=std::max(x0+1,(x+1)*width/w),y0=y*height/h,y1=std::max(y0+1,(y+1)*height/h);float sum[4]={};
        for(int sy=y0;sy<y1;++sy)for(int sx=x0;sx<x1;++sx){const auto p=pixels+(static_cast<std::size_t>(sy)*width+sx)*4;for(int c=0;c<3;++c)sum[c]+=linear[p[c]];sum[3]+=p[3]/255.f;}
        for(int c=0;c<4;++c){const float value=sum[c]/((x1-x0)*(y1-y0));
            out[(static_cast<std::size_t>(y)*w+x)*4+c]=c<3?display[std::clamp(static_cast<int>(std::round(value*4096)),0,4096)]:static_cast<unsigned char>(std::clamp(std::round(value*255),0.f,255.f));}
    }
    return out;
}
}
