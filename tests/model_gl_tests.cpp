#include <cstdlib>
#include "render/ModelRenderer.hpp"
#include "render/Renderer.hpp"
#include "flight/Aircraft.hpp"
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <stdexcept>
namespace {void check(bool v,const char* m){if(!v)throw std::runtime_error(m);}}
int main(int argc,char** argv){if(argc!=3)return 2;GLFWwindow* window=nullptr;try{
 #ifdef GLFW_PLATFORM_NULL
 if(std::getenv("AEROVISTA_HEADLESS"))glfwInitHint(GLFW_PLATFORM,GLFW_PLATFORM_NULL);
#endif
 check(glfwInit()!=0,"GLFW init");
 if(std::getenv("AEROVISTA_HEADLESS"))glfwWindowHint(GLFW_CONTEXT_CREATION_API,GLFW_OSMESA_CONTEXT_API);
glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);window=glfwCreateWindow(64,64,"Model GPU checks",nullptr,nullptr);check(window,"Hidden context");glfwMakeContextCurrent(window);check(gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress))!=0,"GLAD");
 {av::ModelRenderer renderer(argv[1],256,true);const std::filesystem::path fixtures=argv[2];av::Aircraft aircraft;av::Transform pose;aircraft.setPose(pose);aircraft.prepareRender(1);av::RenderFrame frame;frame.eye={0,0,3};frame.viewProjection=glm::ortho(-1.f,1.f,-1.f,1.f,.1f,10.f)*glm::lookAt(frame.eye,glm::vec3(0),glm::vec3(0,1,0));frame.environment.hazeDensity=0;frame.environment.exposure=1;frame.lighting=false;
 auto render=[&](const char* file,glm::mat4 placement=glm::mat4(1)){check(renderer.load(fixtures/file),"GPU asset load");glViewport(0,0,64,64);glEnable(GL_DEPTH_TEST);glClearColor(0,0,.5f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);renderer.draw(frame,aircraft,placement,false,-1,0);glFinish();};
 auto pixel=[](int x,int y){unsigned char rgb[3];glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(x,y,1,1,GL_RGB,GL_UNSIGNED_BYTE,rgb);return glm::ivec3(rgb[0],rgb[1],rgb[2]);};
 render("quad.gltf");auto top=pixel(16,48),bottom=pixel(16,16);check(top.r>150&&top.g<10&&top.b<10&&bottom.b>150&&bottom.r<10,"glTF UV vertical orientation / sRGB shading");auto asset=renderer.asset();const auto loads=renderer.cpuLoads(),uploads=renderer.uploads(),images=renderer.textures();check(renderer.load(fixtures/"."/"quad.gltf")&&renderer.asset()==asset&&renderer.cpuLoads()==loads&&renderer.uploads()==uploads&&renderer.textures()==images,"CPU/GPU/texture cache uploaded duplicate resource");
 {av::ModelRenderer shared(argv[1],256,true);check(shared.load(fixtures/"quad.gltf")&&shared.asset()==asset&&shared.uploads()==0,"Rigid model buffers duplicated in the same GL context");shared.trimCache();check(shared.asset()==asset,"Trimming loses the active asset");}
 render("quad.glb",glm::scale(glm::mat4(1),glm::vec3(-1,1,1)));check(pixel(16,48).g>150,"Negative determinant winding/culling");
 render("pbr.gltf");auto material=renderer.asset()->materials[0];check(material.normalTexture==1&&material.mrTexture==2&&material.aoTexture==3&&material.emissiveTexture==4,"Additional map parsing");
 check(renderer.textures()>=5,"Additional GPU maps not uploaded");frame.normals=true;render("pbr.gltf");auto normal=pixel(32,32);check(normal.b>240&&normal.r>110&&normal.r<145,"Normal map basis or linear decoding");frame.normals=false;
 render("mask.gltf");check(pixel(16,48).b>110&&pixel(16,48).r<10&&pixel(48,48).g>150,"Alpha MASK did not discard texture hole");
 render("blend.gltf");auto blend=pixel(32,32);check(blend.r>blend.g+20&&blend.g>20&&blend.b>20,"Alpha BLEND sort/compositing");
 check(!renderer.load(fixtures/"bad_image.gltf")&&!renderer.asset(),"Invalid image did not choose fallback");check(!renderer.load(fixtures/"does_not_exist.glb"),"Missing model did not choose fallback");check(renderer.load(fixtures/"quad.gltf"),"Cache unusable after fallback");check(glGetError()==GL_NO_ERROR,"Leaked OpenGL error/state");
 // Exercise real depth-only FBOs and the same scene traversal as the flight view.
 av::SunShadow shadow(argv[1]);
 auto depths=[&](const char* file, av::ShadowQuality quality, bool mirrored){
     check(renderer.load(fixtures/file), "Shadow fixture load");
     shadow.begin(glm::vec3(0),glm::normalize(glm::vec3(0,1,1)),quality,1.f);
     // Frame the UV fixture exactly as in the colour tests.
     shadow.depthShader.set("uLightVP",frame.viewProjection);
     const auto model=glm::scale(glm::mat4(1),glm::vec3(mirrored?-1.f:1.f,1.f,1.f));
     renderer.drawDepth(shadow.depthShader,frame,aircraft,model,false,-1);
     GLint viewport[4];
     glGetIntegerv(GL_VIEWPORT,viewport);
     const int size=quality==av::ShadowQuality::High?1024:512;
     check(viewport[2]==size && viewport[3]==size,"Shadow preset resize");
     glm::vec2 samples(1);
     for(int x=0;x<2;++x)
         glReadPixels((2*x+1)*size/4,3*size/4,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&samples[x]);
     shadow.end();
     return samples;
 };
 auto maskDepth=depths("mask.gltf",av::ShadowQuality::Low,false);
 check(maskDepth.x==1.f && maskDepth.y<.99f,"Cutout shadow silhouette");
 maskDepth=depths("mask.gltf",av::ShadowQuality::High,true);
 check(maskDepth.x<.99f && maskDepth.y==1.f,"Mirrored cutout shadow silhouette");
 auto glassDepth=depths("blend.gltf",av::ShadowQuality::Low,false);
 check(glassDepth==glm::vec2(1),"Blended glass cast a solid shadow");
 check(glGetError()==GL_NO_ERROR,"OpenGL error in sun shadow pass");
 std::cout<<"PASS: Low/High depth targets, masked and mirrored silhouettes, blend omission\n";
 std::cout<<"PASS: model textures/UV/sRGB, CPU/GPU/image reuse, reflection winding, alpha mask/blend sorting, malformed texture/missing file fallback and GL state\n";}
 glfwDestroyWindow(window);glfwTerminate();return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';if(window)glfwDestroyWindow(window);glfwTerminate();return 1;}}
