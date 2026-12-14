#pragma once
#include <stdexcept>
#include <string>
#include <algorithm>
#include <cctype>
namespace av {
struct Quality {
    bool low=true;int terrainCells=128,textureSize=512,roadSize=1024;
    float scale=.75f;std::string name="low";
    static bool softwareDriver(std::string renderer){
        std::transform(renderer.begin(),renderer.end(),renderer.begin(),[](unsigned char c){return std::tolower(c);});
        for(const char* name:{"llvmpipe","softpipe","software","swiftshader","swrast","gdi generic","basic render"})if(renderer.find(name)!=std::string::npos)return true;
        return false;
    }
    static Quality forRenderer(std::string renderer){
        if(softwareDriver(renderer))return {true,128,512,1024,.6f,"software"};
        std::transform(renderer.begin(),renderer.end(),renderer.begin(),[](unsigned char c){return std::tolower(c);});
        for(const char* name:{"intel","iris","uhd","vega","radeon graphics","radeon(tm) graphics","renoir","raven","cezanne","rembrandt","phoenix","apple"})
            if(renderer.find(name)!=std::string::npos)return fromName("balanced");
        return fromName("high");
    }
    static int terrainResolution(const std::string& level) {
        if(level=="low")return 64;
        if(level=="medium")return 128;
        if(level=="high")return 256;
        throw std::invalid_argument("Terrain detail must be low, medium or high");
    }
    static Quality fromName(const std::string& name){
        if(name=="auto")return {false,256,2048,2048,1.f,name};
        if(name=="balanced")return {false,128,1024,2048,.85f,name};
        if(name=="low")return {};
        if(name=="high")return {false,256,2048,2048,1.f,"high"};
        throw std::invalid_argument("Quality must be auto, balanced, low or high");
    }
};
}
