#include "render/WaterEffects.hpp"
#include "render/Renderer.hpp"
#include "render/Fog.hpp"
#include "assets/ModelAsset.hpp"
namespace av {
namespace {
Geometry splashGeometry(const std::filesystem::path& root){
    ModelCache cache;const auto asset=cache.load(root/"assets/effects/water/splash.glb");const auto world=modelWorldMatrices(*asset);Geometry out;
    for(std::size_t n=0;n<asset->nodes.size();++n)for(int primitive:asset->nodes[n].primitives){const auto& source=asset->primitives[primitive];const auto base=static_cast<unsigned>(out.vertices.size());
        for(const auto& v:source.vertices)out.vertices.push_back({world[n]*glm::vec4(v.position,1),glm::normalize(glm::mat3(world[n])*v.normal),v.uv,glm::vec3(1)});
        for(auto index:source.indices)out.indices.push_back(base+index);
    }
    return out;
}
}
WaterEffects::WaterEffects(const std::filesystem::path& root):shader_(root/"shaders/water_splash.vert",root/"shaders/water_splash.frag"),splash_(splashGeometry(root)){}
WaterEffectStats WaterEffects::draw(const RenderFrame& frame){
    if(!frame.crash||!frame.crash->water())return {};
    const auto& crash=*frame.crash;WaterEffectStats stats;
    shader_.use();shader_.set("uViewProjection",frame.hasProjection?frame.projection*glm::mat4(glm::mat3(frame.view)):frame.viewProjection);shader_.set("uRasterOrigin",frame.hasProjection?frame.eye:glm::vec3(0));
    shader_.set("uEye",frame.eye);shader_.set("uSunDirection",frame.environment.sunDirection);shader_.set("uSunColour",frame.environment.sunColour);shader_.set("uSunStrength",frame.environment.sunStrength);shader_.set("uAmbient",frame.environment.ambient);shader_.set("uHorizon",frame.environment.horizon);setFogUniforms(shader_,frame.environment);
    frame.localLights.uniforms(shader_);
    glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);glDisable(GL_CULL_FACE);
    for(int pulse=0;pulse<2;++pulse){const float t=crash.age()-pulse*3.2f;if(t<=0||t>(pulse?5.5f:4.2f)||(pulse&&crash.severity()<=.28f))continue;
        const float radius=(pulse?11.f:8.f)*crash.waterSize()*(.45f+crash.severity()*.55f)*(.4f+std::min(t,1.8f)*.65f);
        const float rise=std::sin(glm::clamp(t/(pulse?5.5f:4.2f),0.f,1.f)*glm::pi<float>());
        for(int sheet=0;sheet<2;++sheet){const auto model=glm::translate(glm::mat4(1),glm::vec3((pulse?crash.waterOrigin():crash.impact()).x,crash.waterLevel()-.06f,(pulse?crash.waterOrigin():crash.impact()).z))*glm::rotate(glm::mat4(1),sheet*glm::pi<float>()+pulse*.8f+t*.06f,glm::vec3(0,1,0))*glm::scale(glm::mat4(1),glm::vec3(radius*.8f,radius*(.08f+rise*.55f),radius*.8f));
            shader_.set("uModel",model);shader_.set("uNormalMatrix",glm::transpose(glm::inverse(glm::mat3(model))));shader_.set("uOpacity",glm::smoothstep(0.f,.12f,t)*(1-glm::smoothstep(pulse?3.f:2.f,pulse?5.5f:4.2f,t))*.65f);splash_.draw();stats.triangles+=splash_.triangles();++stats.draws;}
    }
    glEnable(GL_CULL_FACE);return stats;
}
}
