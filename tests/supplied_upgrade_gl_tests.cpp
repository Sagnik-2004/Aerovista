#include "render/Renderer.hpp"
#include "flight/Aircraft.hpp"
#include "game/Fleet.hpp"
#include "game/BoardingStairs.hpp"
#include "game/CameraRig.hpp"
#include "world/SceneryLayout.hpp"
#include <GLFW/glfw3.h>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
namespace {void check(bool v,const char* m){if(!v)throw std::runtime_error(m);}}
int main(int argc,char** argv){if(argc!=3&&argc!=4)return 2;const bool crashOnly=argc==4&&std::string(argv[3])=="--crash-only";if(argc==4&&!crashOnly)return 2;GLFWwindow* window=nullptr;try{
#ifdef GLFW_PLATFORM_NULL
 if(std::getenv("AEROVISTA_HEADLESS"))glfwInitHint(GLFW_PLATFORM,GLFW_PLATFORM_NULL);
#endif
 check(glfwInit(),"GLFW init");if(std::getenv("AEROVISTA_HEADLESS"))glfwWindowHint(GLFW_CONTEXT_CREATION_API,GLFW_OSMESA_CONTEXT_API);
 glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
 constexpr int width=1280,height=720;window=glfwCreateWindow(width,height,"Supplied model and effects",nullptr,nullptr);check(window,"GL context");glfwMakeContextCurrent(window);check(gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress)),"GLAD");
 const std::filesystem::path root=argv[1],output=argv[2];std::filesystem::create_directories(output);
 {
  av::Terrain terrain(256,32768);av::SurfaceWorld world(&terrain);av::Renderer renderer(root,terrain,av::Quality::fromName("balanced"));renderer.setRenderScale(1);renderer.setAntialiasing(4);renderer.configureFleet(2);check(renderer.loadAircraftModel(root/av::aircraftFleet()[2].exterior),"Supplied A380 failed to load");renderer.prepareWreck(true);
  av::Aircraft aircraft;aircraft.transport=true;av::TimeOfDay clock;clock.setHour(14);av::RenderFrame frame;frame.environment=clock.evaluate();frame.environment.hazeDensity=.00003f;frame.aircraftVisible=true;frame.transport=true;frame.hasProjection=true;frame.fleetIndex=2;
  const auto look=[&](glm::vec3 eye,glm::vec3 target){frame.eye=eye;frame.preciseEye=eye;frame.view=glm::lookAt(eye,target,glm::vec3(0,1,0));frame.projection=glm::perspective(glm::radians(55.f),float(width)/height,.35f,180000.f);frame.viewProjection=frame.projection*frame.view;};
  const auto capture=[&](const std::string& name,bool selected=false,bool effects=true){
   renderer.shadowPass(frame,frame.environment.night>.9f?av::ShadowQuality::High:av::ShadowQuality::Off,1,false,aircraft,selected,av::fleetModelTransform(2),false,-1);
   renderer.begin(width,height,frame);renderer.terrain();renderer.water();renderer.airport();renderer.scenery();if(!crashOnly)renderer.forests();
   if(selected)renderer.importedAircraft(aircraft,av::fleetModelTransform(2),false,-1,-1,false);renderer.boardingVehicle();renderer.wreck();av::SmokePool empty(1);if(effects)renderer.transparency(empty,1);renderer.finish();renderer.screenshot(output/name,width,height);check(glGetError()==GL_NO_ERROR,"Supplied upgrade GL error");};
  for(int a=0;a<(crashOnly?0:6);++a){frame.departureAirport=a;frame.aircraft=av::fleetPose(2,a);aircraft.resetFlightPose(frame.aircraft,true);aircraft.prepareRender(1);
   const auto p=frame.aircraft.position;const auto stairs=av::fleetBoardingStairs(2,frame.aircraft,world);frame.stairsVisible=stairs.valid;frame.stairsRoot=stairs.root;frame.stairsHeight=stairs.height;
   look(p+glm::vec3(-110,22,35),p+glm::vec3(0,4,0));capture(std::string("etihad-")+av::regionAirports()[a].code+".png",true);
  }
  frame.stairsVisible=false;frame.departureAirport=0;frame.aircraftVisible=false;
  const auto buildings=av::worldBuildings(terrain);av::GroundReport report;bool found=false;
  for(const auto& b:buildings){if(b.detail||b.roof||b.half.y<80)continue;
   for(auto normal:{glm::vec3(0,0,1),glm::vec3(1,0,0),glm::vec3(0,0,-1),glm::vec3(-1,0,0)}){
    const auto impact=b.centre+normal*b.half+glm::vec3(0,b.half.y*.15f,0);
    if(world.obstacle(impact+normal*16.f,impact+normal*115.f+glm::vec3(0,25,0),1))continue;
    report.impactStructure=true;report.structureCentre=b.centre;report.structureHalf=b.half;report.impactPoint=impact;report.impactNormal=normal;found=true;break;
   }if(found)break;
  }check(found,"No clear building crash view");
  frame.aircraft=av::fleetPose(2,0);frame.aircraft.position=glm::vec3(report.impactPoint)+glm::vec3(report.impactNormal)*25.f;frame.aircraft.rotation=glm::angleAxis(std::atan2(float(report.impactNormal.x),float(report.impactNormal.z)),glm::vec3(0,1,0));aircraft.resetFlightPose(frame.aircraft,false);aircraft.prepareRender(1);
  av::CrashSequence crash;crash.begin(frame.aircraft,{0,-1,-85},report,true);frame.crash=&crash;
  look(glm::vec3(report.impactPoint)+glm::vec3(report.impactNormal)*115.f+glm::vec3(0,25,0),glm::vec3(report.impactPoint)+glm::vec3(0,20,0));
  av::CameraRig camera;camera.orbitYaw=glm::degrees(std::atan2(float(report.impactNormal.x),-float(report.impactNormal.z)));camera.orbitPitch=24;camera.orbitDistance=85;camera.update(.016f,frame.aircraft,frame.aircraft,true);
  if(crashOnly)camera.beginCrashView(crash.cameraTarget(),85);
  const std::vector<float> moments=crashOnly?std::vector<float>{.35f,2.4f,5.5f,16.f}:std::vector<float>{.05f,.35f,1.f,2.4f,5.5f,10.f,16.f,35.f,52.f};
  for(float time:moments){while(crash.age()<time-.0001f){const float dt=std::min(1.f/120,time-crash.age());crash.step(dt,world,{3,0,0});if(crashOnly)camera.crashView(crash.cameraTarget(),dt,world);}frame.seconds=crash.age();if(!crashOnly){camera.orbitDistance=crash.viewRadius();camera.crashView(crash.focus(),.016f,world);}look(camera.eye(),camera.target());capture("building-crash-"+std::to_string(int(time*100))+".png");check(frame.localLights.fireStrength>0,"Crash does not illuminate the building");
   if(time==2.4f){std::vector<unsigned char> with(width*height*3),without(with.size());glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,with.data());capture("building-no-particles.png",false,false);glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,without.data());std::size_t changed=0;for(std::size_t i=0;i<with.size();++i)changed+=std::abs(int(with[i])-int(without[i]))>8;check(changed>2000,"Crash effects are hidden or fail to render");}
  }
  if(crashOnly){const float before=camera.orbitDistance;camera.zoom(-15);camera.turn(30,-5);for(int tick=0;tick<120;++tick)camera.crashView(crash.cameraTarget(),1.f/60,world);look(camera.eye(),camera.target());capture("crash-user-zoom-and-look.png");check(std::abs(camera.orbitDistance-(before-15))<.001f,"Crash camera overrides user zoom");}
  if(!crashOnly){frame.crash=nullptr;world.clearDamage();frame.seconds=4;clock.setHour(23);frame.environment=clock.evaluate();frame.environment.hazeDensity=.00002f;frame.aircraft=av::fleetPose(0,0);
  for(float distance:{5000.f,1800.f,350.f}){look({-80,std::max(35.f,distance*.055f),1400+distance},{0,0,250});capture("runway-night-"+std::to_string(int(distance))+".png");}
  look({105,8,40},{145,24,80});capture("pole-night-near.png");check(frame.localLights.shadow&&frame.localLights.count>0,"Low taxi lights have no valid night shadow pass");look({-600,120,900},{145,24,80});capture("pole-night-far.png");
  clock.setHour(18.5);frame.environment=clock.evaluate();look({-80,40,2500},{0,0,400});capture("runway-dusk.png");}
 }
 glfwDestroyWindow(window);glfwTerminate();std::cout<<(crashOnly?"PASS: component explosions, burning debris, modest runtime crash camera, persistent user zoom/look, building illumination and particle visibility render without GL errors\n":"PASS: Etihad widebody at all six airports, animated textured building explosion/fire/mushroom smoke, crash lighting, near/far night and dusk lamps render without GL errors\n");return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';if(window)glfwDestroyWindow(window);glfwTerminate();return 1;}}
