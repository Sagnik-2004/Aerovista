#include "render/LocalLights.hpp"
namespace av {
void LocalLightSample::uniforms(Shader& shader)const{
    shader.set("uFirePosition",firePosition);shader.set("uFireStrength",fireStrength);
    shader.set("uLocalLightCount",count);shader.set("uLocalShadowMap",12);shader.set("uLocalShadowEnabled",shadow?1:0);
    shader.set("uLocalLightVP",projection);
    for(int i=0;i<count;++i){shader.set(("uLocalPosition["+std::to_string(i)+"]").c_str(),positions[i]);shader.set(("uLocalColour["+std::to_string(i)+"]").c_str(),colours[i]);}
}
}
