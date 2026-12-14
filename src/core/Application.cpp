#include "core/Application.hpp"
#include "game/BoardingStairs.hpp"
#include "core/Window.hpp"
#include "core/Log.hpp"
#include "core/FramePacing.hpp"
#include <fstream>
#include "render/Renderer.hpp"
#include "render/Quality.hpp"
#include <vector>
#include <iomanip>
#include "world/Airport.hpp"
#include "world/Region.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cmath>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace av {
namespace {
int number(const std::string& text,const std::string& option) {
    std::size_t pos=0;int value=0;
    try {value=std::stoi(text,&pos);}catch(...) {throw std::runtime_error("Invalid value for "+option);}
    if(pos!=text.size()) throw std::runtime_error("Invalid value for "+option);
    return value;
}
}
Options parseOptions(int argc,char** argv) {
    Options options;
    for(int i=1;i<argc;++i) {
        const std::string arg=argv[i];
        auto value=[&]() { if(i+1>=argc) throw std::runtime_error("Missing value after "+arg);return std::string(argv[++i]); };
        auto scalar=[&](){const auto text=value();std::size_t used=0;const float f=std::stof(text,&used);if(used!=text.size()||!std::isfinite(f))throw std::runtime_error("Expected finite numeric parameter");return f;};
        if(arg=="--profile")options.profile=value();
        else if(arg=="--aircraft"){options.aircraft=value();fleetIndex(options.aircraft);}
        else if(arg=="--classic-world")options.classicWorld=true;
        else if(arg=="--destination-approach"){options.departure=1;options.scenario="approach";}
        else if(arg=="--airport"||arg=="--destination"){
            const auto code=value();bool found=false;
            for(std::size_t i=0;i<regionAirports().size();++i)if(code==regionAirports()[i].code){if(arg=="--destination")options.destination=static_cast<int>(i);else options.departure=static_cast<int>(i);found=true;}
            if(!found)throw std::runtime_error("Airport must be AVC, AVH, AVT, AVS, AVD or AVI");
        }
        else if(arg=="--aircraft-model")options.aircraftModel=value();
        else if(arg=="--procedural")options.procedural=true;
        else if(arg=="--model-scale"){options.modelScale=scalar();if(options.modelScale<.001f||options.modelScale>1000)throw std::runtime_error("Model scale .001..1000");}
        else if(arg=="--model-yaw")options.modelYaw=scalar();
        else if(arg=="--model-offset"){for(int c=0;c<3;++c)options.modelOffset[c]=scalar();}
        else if(arg=="--resource-root") options.resourceRoot=value();
        else if(arg=="--config") options.configFile=value();
        else if(arg=="--quality"){options.quality=value();Quality::fromName(options.quality);}
        else if(arg=="--msaa"){options.msaa=number(value(),arg);if(options.msaa!=0&&options.msaa!=2&&options.msaa!=4&&options.msaa!=8)throw std::runtime_error("--msaa expects 0, 2, 4 or 8");}
        else if(arg=="--no-fxaa")options.noFXAA=true;
        else if(arg=="--no-adaptive")options.noAdaptive=true;
        else if(arg=="--shadows"){
            options.shadows=value();
            if(options.shadows!="off" && options.shadows!="low" && options.shadows!="high")
                throw std::runtime_error("--shadows expects off, low or high");
        }
        else if(arg=="--weather"){options.weather=value();WeatherSettings::preset(options.weather);}
        else if(arg=="--seed"){const int seed=number(value(),arg);if(seed<0)throw std::runtime_error("Seed must be 0..2147483647");options.seed=static_cast<std::uint32_t>(seed);}
        else if(arg=="--terrain-detail"){options.terrainDetail=value();Quality::terrainResolution(options.terrainDetail);}
        else if(arg=="--time-preset"){options.timePreset=value();TimeOfDay::presetHour(options.timePreset);}
        else if(arg=="--rain"){options.rain=scalar();if(options.rain<0||options.rain>1)throw std::runtime_error("Rain must be 0..1");}
        else if(arg=="--clouds"){options.clouds=scalar();if(options.clouds<0||options.clouds>1)throw std::runtime_error("Clouds must be 0..1");}
        else if(arg=="--gusts"){options.gusts=scalar();if(options.gusts<0||options.gusts>10)throw std::runtime_error("Gusts must be 0..10 m/s");}
        else if(arg=="--turbulence"){options.turbulence=scalar();if(options.turbulence<0||options.turbulence>2)throw std::runtime_error("Turbulence must be 0..2");}
        else if(arg=="--no-culling")options.noCulling=true;
        else if(arg=="--smoke"){
            options.smoke=value();
            if(options.smoke!="off" && options.smoke!="exhaust" && options.smoke!="trail")
                throw std::runtime_error("--smoke expects off, exhaust or trail");
        }
        else if(arg=="--no-fog")options.noFog=true;
        else if(arg=="--fog-density"){
            options.fogDensity=scalar();
            if(options.fogDensity<0||options.fogDensity>.03f)throw std::runtime_error("Fog density must be 0...03");
        }
        else if(arg=="--fog-falloff"){
            options.fogFalloff=scalar();
            if(options.fogFalloff<0||options.fogFalloff>.05f)throw std::runtime_error("Fog falloff must be 0...05");
        }
        else if(arg=="--shadow-debug")options.shadowDebug=true;
        else if(arg=="--render-scale"){
            const auto text=value();std::size_t used=0;options.renderScale=std::stof(text,&used);
            if(used!=text.size()||!std::isfinite(options.renderScale)||options.renderScale<.5f||options.renderScale>1)throw std::runtime_error("--render-scale must be .5..1");
        }
        else if(arg=="--benchmark"){options.benchmarkFrames=number(value(),arg);if(options.benchmarkFrames<30||options.benchmarkFrames>10000)throw std::runtime_error("--benchmark must be 30..10000 frames");}
        else if(arg=="--demo-circuit"){options.demoCircuit=true;options.scenario="runway";}
        else if(arg=="--demo-boarding"){options.demoBoarding=true;options.scenario="hangar";}
        else if(arg=="--demo-crash"){options.demoCrash=value();if(options.demoCrash!="building"&&options.demoCrash!="mountain"&&options.demoCrash!="water")throw std::runtime_error("--demo-crash expects building, mountain or water");options.scenario="cruise";}
        else if(arg=="--preview")options.preview=true;
        else if(arg=="--paused")options.paused=true;
        else if(arg=="--flight-config")options.flightConfig=value();
        else if(arg=="--telemetry")options.telemetry=value();
        else if(arg=="--scenario"){
            options.scenario=value();const auto& n=options.scenario;
            if(n!="hangar"&&n!="runway"&&n!="approach"&&n!="cruise"&&n!="glide"&&n!="stall"&&n!="banked")throw std::runtime_error("Use --scenario hangar, runway, approach, cruise, glide, stall or banked");
        }
        else if(arg=="--wind"){
            for(int c=0;c<3;++c){const auto text=value();std::size_t used=0;options.wind[c]=std::stod(text,&used);if(used!=text.size()||!std::isfinite(options.wind[c]))throw std::runtime_error("Wind requires three finite m/s values");}
            if(glm::length(options.wind)>150)throw std::runtime_error("Wind magnitude must be <=150 m/s");
            options.windOverride=true;
        }
        else if(arg=="--controls") options.controlsFile=value();
        else if(arg=="--time"){options.time=value();TimeOfDay::parseTime(options.time);}
        else if(arg=="--cycle")options.cycle=true;
        else if(arg=="--no-textures")options.noTextures=true;
        else if(arg=="--unlit")options.unlit=true;
        else if(arg=="--normals")options.normals=true;
        else if(arg=="--world-view"){options.worldView=value();if(options.worldView!="airport"&&options.worldView!="coast"&&options.worldView!="ridge"&&options.worldView!="overview"&&options.worldView!="archipelago"&&options.worldView!="bridge"&&options.worldView!="lake"&&options.worldView!="tabletop"&&options.worldView!="shore"&&options.worldView!="desert"&&options.worldView!="alpine"&&options.worldView!="apron"&&options.worldView!="city"&&options.worldView!="grass"&&options.worldView!="forest"&&options.worldView!="village")throw std::runtime_error("World view must be airport, coast, ridge, overview, archipelago, bridge, lake, tabletop, shore, desert, alpine, apron, city, grass, forest or village");}
        else if(arg=="--camera") {options.camera=value();parseCameraMode(options.camera);}
        else if(arg=="--axes") options.axes=true;
        else if(arg=="--demo-pose") options.demoPose=true;
        else if(arg=="--log") options.logFile=value();
        else if(arg=="--screenshot") options.screenshot=value();
        else if(arg=="--frames") {options.frames=number(value(),arg);if(options.frames<1 || options.frames>1000000) throw std::runtime_error("--frames must be 1..1000000");}
        else if(arg=="--hidden") options.hidden=true;
        else if(arg=="--no-ui") options.noUi=true;
        else if(arg=="--no-vsync") options.noVsync=true;
        else if(arg=="--size") {
            const auto text=value();const auto x=text.find('x');
            if(x==std::string::npos) throw std::runtime_error("Use --size WIDTHxHEIGHT");
            options.width=number(text.substr(0,x),arg);options.height=number(text.substr(x+1),arg);
            if(options.width<640 || options.width>3840 || options.height<360 || options.height>2160) throw std::runtime_error("--size outside 640x360 .. 3840x2160");
        }
        else throw std::runtime_error("Unknown option: "+arg+" (use --help)");
    }
    if(!options.screenshot.empty() && options.frames==0) throw std::runtime_error("--screenshot requires --frames N; use F12 for interactive captures");
    if(options.benchmarkFrames&&options.frames)throw std::runtime_error("Use --benchmark or --frames, not both");
    if(options.worldView!="airport"||options.demoPose)options.preview=true;
    if(options.demoCircuit)options.scenario="runway";
    if(options.demoBoarding){if(options.demoCircuit||options.preview||options.aircraft!="b738"||options.classicWorld)throw std::runtime_error("Boarding demo requires the passenger jet in the expanded hangar scenario");options.scenario="hangar";}
    if(options.classicWorld&&options.aircraft=="b738")options.aircraft="trainer";
    return options;
}
void printHelp() {
    std::cout << "AeroVista 0.10.2 - world and passenger aircraft expansion\n"
      "  --help                    Print this help (no display required)\n"
      "  --aircraft b738|b752|a380|c182|mig29|beluga  Select flyable aircraft\n"
      "  --destination AVH         Destination airport (same codes as --airport)\n"
      "  --classic-world           Original 4 km world and trainer\n"
      "  --destination-approach    Start on final approach to AVH\n"
      "  --aircraft-model PATH     Local GLB/glTF (default prepared aircraft for selected profile)\n"
      "  --procedural              Start with the procedural aircraft (F7 toggles)\n"
      "  --model-scale X           Visual model scale .001..1000 (default 1)\n"
      "  --model-yaw DEGREES       Visual model axis correction\n"
      "  --model-offset X Y Z      Visual model translation in body metres\n"
      "  --resource-root PATH      Folder containing shaders/ and config/\n"
      "  --config PATH             Override app.ini\n"
      "  --quality auto|balanced|low|high  Auto selects a suitable profile\n"
      "  --msaa 0|2|4|8           Geometry samples in the 3D scene buffer\n"
      "  --no-fxaa                Disable display-space edge smoothing\n"
      "  --no-adaptive            Keep the selected scene scale fixed\n"
      "  --weather calm|breezy|rain Seeded weather preset (default calm)\n"
      "  --seed 47                 Weather and terrain seed, 0..2147483647\n"
      "  --gusts 2                 Gust amplitude in m/s, 0..10\n"
      "  --turbulence .5           Simple buffeting strength, 0..2\n"
      "  --rain .7                 Rain intensity, 0..1\n"
      "  --clouds .5               Sky cloud coverage, 0..1\n"
      "  --time-preset morning     dawn/morning/noon/afternoon/evening/night\n"
      "  --terrain-detail medium   expanded: 256/384/512 cells; classic: 64/128/256\n"
      "  --no-culling              Draw all chunks/particles for comparison\n"
      "  --smoke off|exhaust|trail Engine smoke mode (F10 emission toggle)\n"
      "  --no-fog                  Disable atmosphere fog (F11 toggles)\n"
      "  --fog-density .002        Base extinction coefficient 0...03 per metre\n"
      "  --fog-falloff .006        Height falloff 0...05 (zero is uniform fog)\n"
      "  --shadows off|low|high    Override shadow preset (F8 cycles)\n"
      "  --shadow-debug            Show sun depth map during daylight (F9)\n"
      "  --render-scale .75        Scene resolution .5..1; UI stays sharp\n"
      "  --benchmark 180           30 warm-up + 180 measured frames; VSync off\n"
      "  Default session: walk to the hangar and press Enter near a cockpit door.\n"
      "  Walking uses W/A/S/D, Shift and right-mouse look. Enter boards/exits.\n"
      "  --scenario NAME           hangar (default) / runway / approach / cruise / glide / stall / banked\n"
      "  --demo-circuit            Feedback pilot: runway-flight-runway demo (F6)\n"
      "  --demo-boarding           Walk to the stair vehicle, climb and enter the cockpit\n"
      "  --demo-crash building|mountain|water  Collision and distinct aftermath\n"
      "  --preview                 Stage 2/3 pose lab instead of physics\n"
      "  --paused                  Start paused (Space resumes)\n"
      "  --flight-config PATH      Aircraft parameters (default config/flight.ini)\n"
      "  --wind X Y Z              Air-mass velocity in world m/s\n"
      "  --telemetry FILE.csv      Record 5Hz simulation telemetry\n"
      "  --controls PATH           Live-reloadable controls file\n"
      "  --camera MODE             cockpit / chase / orbit / window / hud\n"
      "  --axes                    Show coordinate/pivot axes\n"
      "  --time HH:MM              Select any time (or decimal hour)\n"
      "  --cycle                   Enable advancing day/night clock\n"
      "  --world-view VIEW         airport/coast/ridge/overview/archipelago/bridge/lake/tabletop/shore/desert/alpine/apron/city/grass\n"
      "  --airport CODE            Start at AVC / AVH / AVT / AVS / AVD / AVI\n"
      "  --profile FILE.csv        Buffered frame-time trace, saved on clean exit\n"
      "  --no-textures             Compare materials without texture maps\n"
      "  --unlit                   Compare without surface lighting\n"
      "  --normals                 Surface-normal debug view\n"
      "  --demo-pose               Start raised and rotated (not physical flight)\n"
      "  --log PATH                Log file (default logs/aerovista.log)\n"
      "  --size 1280x720           Override window dimensions\n"
      "  --no-vsync               Disable swap interval for diagnostics\n"
      "  --no-ui                  Hide all UI\n"
      "  --hidden                 Create an invisible window (still needs a display)\n"
      "  --frames N               Render N frames, using 1/60 s simulation time per frame\n"
      "  --screenshot FILE.png    Capture the final frame, with --frames N\n";
}
Application::Application(Config config,const Options& options,const std::filesystem::path& root):root_(root),config_(config),options_(options),clock_(config.fixedHz,config.maxCatchupSteps),terrain_(8,4096,options.seed) {
    if(options.width) {config_.width=options.width;config_.height=options.height;}
    if(options.noVsync||options.benchmarkFrames)config_.vsync=false;
    window_=std::make_unique<Window>(config_,input_,options.hidden);driver_=window_->driverReport();
    const auto requestedQuality=options.quality.empty()?config_.quality:options.quality;
    auto quality=Quality::fromName(requestedQuality);
    const bool softwareAuto=requestedQuality=="auto"&&window_->softwareRenderer();
    if(requestedQuality=="auto"){quality=Quality::forRenderer(reinterpret_cast<const char*>(glGetString(GL_RENDERER)));if(quality.name=="high")quality.name="auto";}
    const int cells=options.terrainDetail.empty()?(options.classicWorld?quality.terrainCells:(quality.name=="high"||quality.name=="auto")?512:quality.name=="low"||softwareAuto?256:384):
        options.classicWorld?Quality::terrainResolution(options.terrainDetail):options.terrainDetail=="low"?256:options.terrainDetail=="medium"?384:512;
    terrain_=Terrain(cells,options.classicWorld?4096:32768,options.seed);
    if(softwareAuto)log::info("Automatic software-rendering profile: reduced scene resolution, Low shaders and shadows off. Explicit --quality high remains available.");
    const auto shadowPreset = options.shadows.empty() ? (softwareAuto?std::string("off"):requestedQuality=="auto"&&quality.name=="auto"?std::string("high"):quality.name) : options.shadows;
    settings_.shadowQuality = shadowPreset=="off" ? 0 : shadowPreset=="high" ? 2 : 1;
    settings_.shadowDebug = options.shadowDebug;
    smoke_=SmokePool(quality.low?384:1024);
    settings_.smoke.enabled=options.smoke!="off";
    settings_.smoke.trail=options.smoke=="trail";
    settings_.smokeCapacity=smoke_.capacity();
    settings_.quality=quality.name;settings_.renderScale=options.renderScale>0?options.renderScale:config_.renderScale>0?config_.renderScale:quality.scale;
    if(options.noVsync||options.benchmarkFrames) config_.vsync=false;
    settings_.showPanel=config_.showPanel;settings_.wireframe=config_.wireframe;settings_.vsync=config_.vsync;
    controlsPath_=options.controlsFile.empty()?root/"config/controls.ini":std::filesystem::absolute(options.controlsFile);
    controls_=Controls::load(controlsPath_);controlsStatus_="Loaded "+controlsPath_.string();
    camera_.setMode(parseCameraMode(options.camera));settings_.axes=options.axes;
    activeAircraft_=fleetIndex(options.aircraft);settings_.aircraftIndex=activeAircraft_;
    dynamics_=FlightSimulation(options.flightConfig.empty()?fleetParameters(activeAircraft_,root):FlightParameters::load(options.flightConfig),&terrain_);
    settings_.weather=WeatherSettings::preset(options.weather);settings_.weather.seed=options.seed;
    settings_.weatherPreset=options.weather=="rain"?2:options.weather=="breezy"?1:0;
    if(options.weather=="calm")settings_.weather.wind=glm::vec3(dynamics_.wind());
    if(options.windOverride)settings_.weather.wind=glm::vec3(options.wind);
    if(options.gusts>=0)settings_.weather.gusts=options.gusts;
    if(options.turbulence>=0)settings_.weather.turbulence=options.turbulence;
    if(options.rain>=0)settings_.weather.rain=options.rain;
    if(options.clouds>=0)settings_.weather.clouds=options.clouds;
    settings_.terrainCells=terrain_.coreCells();settings_.culling=!options.noCulling;settings_.flightMode=!options.preview;settings_.paused=options.paused;settings_.demoCircuit=options.demoCircuit;
    course_=CheckpointCourse::load(root/(terrain_.expanded()?"config/region_checkpoints.csv":"config/checkpoints.csv"));
    if(!options.telemetry.empty())recorder_=std::make_unique<FlightRecorder>(options.telemetry);
    player_.setTransport(aircraftFleet()[activeAircraft_].stairs);player_.setExpanded(terrain_.expanded());aircraft_.transport=dynamics_.parameters().transport();
    settings_.departureAirport=options.departure;settings_.destinationAirport=options.destination;journey_.setDestination(options.destination);
    if(settings_.flightMode)respawnFlight(options.scenario);
    if(options.demoPose){auto p=aircraft_.pose();p.position.y=8;p.rotation=glm::quat(glm::radians(glm::vec3(10,25,-22)));aircraft_.setPose(p);}
    time_=TimeOfDay::load(root/"config/time.ini");
    if(options.weather=="rain"){time_.hazeDensity=terrain_.expanded()?.0003f:.0012f;time_.fogFalloff=.008f;}
    if(terrain_.expanded()&&options.weather!="rain")time_.hazeDensity=.00007f;
    if(!options.timePreset.empty())time_.setHour(TimeOfDay::presetHour(options.timePreset));
    if(!options.time.empty())time_.setHour(TimeOfDay::parseTime(options.time));
    if(options.cycle)time_.cycling=true;
    if(options.noFog)time_.fogEnabled=false;
    if(options.fogDensity>=0)time_.hazeDensity=options.fogDensity;
    if(options.fogFalloff>=0)time_.fogFalloff=options.fogFalloff;
    settings_.textures=!options.noTextures;settings_.lighting=!options.unlit;settings_.normals=options.normals;
    settings_.worldView=options.worldView=="coast"?2:options.worldView=="ridge"?3:options.worldView=="overview"?4:options.worldView=="archipelago"?5:options.worldView=="bridge"?6:options.worldView=="lake"?7:options.worldView=="tabletop"?10:options.worldView=="shore"?11:options.worldView=="desert"?12:options.worldView=="alpine"?13:options.worldView=="apron"?14:options.worldView=="city"?15:options.worldView=="grass"?16:options.worldView=="forest"?17:options.worldView=="village"?18:0;
    renderer_=std::make_unique<Renderer>(root,terrain_,quality);
    settings_.msaa=options.msaa<0?(softwareAuto?0:config_.msaa):options.msaa;settings_.fxaa=config_.fxaa&&!options.noFXAA;
    settings_.softwareRenderer=window_->softwareRenderer();
    settings_.automaticQuality=requestedQuality=="auto"&&config_.adaptive&&!options.noAdaptive&&options.renderScale==0&&config_.renderScale==0;
    adaptive_.reset(settings_.softwareRenderer,settings_.renderScale);
    renderer_->setAntialiasing(settings_.msaa);renderer_->setFXAA(settings_.fxaa);settings_.actualMSAA=renderer_->samples();
    modelPath_=options.aircraftModel.empty()?root/aircraftFleet()[activeAircraft_].exterior:std::filesystem::absolute(options.aircraftModel);settings_.importedModel=!options.procedural;settings_.modelScale=options.modelScale;settings_.modelYaw=options.modelYaw;settings_.modelOffset=options.modelOffset;
    // Upload the selected aircraft before the first interactive frame, including F7 fallback switching.
    renderer_->configureFleet(activeAircraft_);
    modelAttempted_=true;settings_.modelAvailable=*aircraftFleet()[activeAircraft_].exterior&&renderer_->loadAircraftModel(modelPath_);settings_.modelAsset=renderer_->models().asset();settings_.modelStatus=renderer_->models().status();settings_.modelCpuLoads=renderer_->models().cpuLoads();settings_.modelCpuHits=renderer_->models().cpuHits();settings_.modelUploads=renderer_->models().uploads();settings_.modelTextures=renderer_->models().textures();
    renderer_->prepareWreck(dynamics_.parameters().transport());
    if(activeAircraft_==3)camera_.cockpitPitch=-8;
    if(dynamics_.parameters().transport()){camera_.orbitDistance=75;camera_.chaseDistance=80;camera_.cockpitPitch=-10;}
    log::info("Scene scale="+std::to_string(settings_.renderScale)+"; UI uses native framebuffer resolution");
    if(!options.noUi){panel_=std::make_unique<BootstrapPanel>(window_->handle());panel_->prepareMap(terrain_);}
    log::info("Preparing render pipelines...");
    aircraft_.prepareRender(1);
    RenderFrame warm;warm.fleetIndex=activeAircraft_;warm.departureAirport=player_.homeAirport();warm.environment=weatherEnvironment(time_.evaluate(),settings_.weather);warm.weather=settings_.weather;warm.transport=dynamics_.parameters().transport();
    const auto stairs=fleetBoardingStairs(activeAircraft_,aircraft_.renderedPose(),dynamics_.world());warm.stairsVisible=aircraftFleet()[activeAircraft_].stairs&&stairs.valid;warm.stairsRoot=stairs.root;warm.stairsHeight=stairs.height;
    const auto placement=glm::translate(glm::mat4(1),settings_.modelOffset)*glm::rotate(glm::mat4(1),glm::radians(settings_.modelYaw),glm::vec3(0,1,0))*glm::scale(glm::mat4(1),glm::vec3(settings_.modelScale))*fleetModelTransform(activeAircraft_);
    int framebufferWidth=0,framebufferHeight=0;window_->size(framebufferWidth,framebufferHeight);renderer_->setRenderScale(settings_.renderScale);
    renderer_->prewarm(framebufferWidth,framebufferHeight,warm,aircraft_,settings_.importedModel&&settings_.modelAvailable,placement,static_cast<ShadowQuality>(settings_.shadowQuality));
    log::info(std::string("World expansion: ")+(settings_.flightMode?"taxi / flight / landing":"pose lab")+"; initial camera="+options.camera);
    log::info("Environment: "+time_.label()+", world view="+options.worldView);
    log::info(controlsStatus_);log::info("Resources prepared; starting render loop");
}
Application::~Application() { panel_.reset();renderer_.reset();window_.reset(); }
Transform Application::physicalPose()const{
    Transform pose;pose.scale=glm::vec3(dynamics_.parameters().bodyScale);pose.position=glm::vec3(dynamics_.state().position);pose.rotation=glm::quat(dynamics_.state().orientation);return pose;
}
FlightInputs Application::flightInputs(const PoseCommands& c)const{
    FlightInputs u;u.pitch=c.pitch;u.roll=c.roll;u.yaw=c.yaw;
    u.throttle=settings_.throttle;u.trim=settings_.trim;u.engineOn=settings_.engineOn;
    u.flaps=dynamics_.systems().flaps;u.gear=dynamics_.systems().gear;return u;
}
bool Application::surfaceAt(glm::dvec3 p,double& height)const{
    const auto surface=dynamics_.world().sample(p.x,p.z);height=surface.height;return surface.valid;
}
void Application::selectAircraft(int index,bool keepPilot){
    if(index<0||index>=int(aircraftFleet().size()))return;
    const auto feet=player_.feet();activeAircraft_=index;settings_.aircraftIndex=index;options_.aircraft=aircraftFleet()[index].id;
    dynamics_=FlightSimulation(fleetParameters(index,root_),&terrain_);player_.setTransport(aircraftFleet()[activeAircraft_].stairs);aircraft_.transport=dynamics_.parameters().transport();
    renderer_->configureFleet(index);modelPath_=root_/aircraftFleet()[index].exterior;modelAttempted_=true;
    settings_.modelAvailable=*aircraftFleet()[index].exterior&&renderer_->loadAircraftModel(modelPath_);settings_.importedModel=true;
    settings_.modelAsset=renderer_->models().asset();settings_.modelStatus=settings_.modelAvailable?renderer_->models().status():"Authored AeroVista airframe";
    renderer_->prepareWreck(dynamics_.parameters().transport());respawnFlight("hangar");if(keepPilot)player_.place(feet);
    log::info(std::string("Fleet selected: ")+aircraftFleet()[index].name);
}
void Application::refreshGameplay(){
    settings_.expanded=terrain_.expanded();settings_.transport=dynamics_.parameters().transport();
    settings_.worldPosition=player_.onFoot()?player_.feet():settings_.flightMode?glm::vec3(dynamics_.state().position):aircraft_.pose().position;
    const auto facing=player_.onFoot()?player_.direction():(settings_.flightMode?physicalPose().rotation:aircraft_.pose().rotation)*glm::vec3(0,0,-1);
    settings_.worldDirection={facing.x,facing.z};
    journey_.setDestination(settings_.destinationAirport);
    journey_.update(dynamics_,settings_.parkingBrake,settings_.engineOn,settings_.throttle);
    settings_.tripDeparted=journey_.departed();settings_.tripComplete=journey_.complete();
    settings_.routeDistance=journey_.distance(dynamics_.state().position);
    settings_.routeHeading=journey_.bearing(dynamics_.state().position);
    settings_.onFoot=player_.onFoot();
    const auto parked=parkedState(dynamics_,settings_.parkingBrake,settings_.engineOn,settings_.throttle);
    settings_.interaction=player_.prompt(physicalPose(),parked,dynamics_.world());
    settings_.playerMessage=player_.message();
    if(player_.onFoot()&&!player_.boarding()&&terrain_.expanded()){float nearest=48;int choice=-1;
        for(int a=0;a<6;++a)for(int f=0;f<int(aircraftFleet().size());++f){if(a==settings_.departureAirport&&f==activeAircraft_)continue;const auto p=fleetPose(f,a).position;const auto delta=glm::vec2(p.x-player_.feet().x,p.z-player_.feet().z);if(glm::length(delta)<nearest){nearest=glm::length(delta);choice=f;}}
        if(choice>=0)settings_.interaction=std::string("Enter - select ")+aircraftFleet()[choice].name+" in this hangar, then approach its door.";
    }
    settings_.gateNext=course_.next();settings_.gateCount=course_.gates().size();
    settings_.gateDistance=course_.complete()?0:glm::length(course_.gates()[course_.next()].centre-dynamics_.state().position);
    if(!course_.complete()){
        const auto delta=course_.gates()[course_.next()].centre-dynamics_.state().position;
        settings_.gateHeading=std::fmod(glm::degrees(std::atan2(delta.x,-delta.z))+360.,360.);
        settings_.gateAltitude=course_.gates()[course_.next()].centre.y-Terrain::seaLevel;
    }
    if(!settings_.flightMode)settings_.objective="Pose lab";
    else if(player_.onFoot()){
        const auto p=dynamics_.state().position;
        settings_.objective=course_.complete()&&dynamics_.ground().landings>0?
            "Course complete. Aircraft parked.":
            p.x>38.5&&p.x<57.5&&p.z>9.5&&p.z<34.5?
            "Walk to the aircraft inside the open hangar.":"Aircraft parked. Approach a cockpit door to board.";
    }
    else if(course_.complete())settings_.objective="All gates passed. Land, stop, shut down and exit.";
    else if(dynamics_.ground().onGround){
        const auto p=dynamics_.state().position;
        settings_.objective=p.x>35&&p.z<40?"Taxi west through the open hangar doorway.":
                            p.x>12?"Follow the yellow taxi line to runway entry (0,225).":
                            "Line up toward -Z, release the brake and take off.";
    }
    else settings_.objective="Fly through the highlighted gate in order.";
    if(terrain_.expanded()&&settings_.flightMode){
        if(journey_.complete())settings_.objective=std::string("Journey complete: ")+regionAirports()[settings_.destinationAirport].name+", parked safely.";
        else if(player_.onFoot())settings_.objective=!aircraftFleet()[activeAircraft_].stairs?"Walk to the cockpit side and press Enter to board.":player_.boarding()?"Climb the stairs to the forward left passenger door.":"Walk to the mobile boarding stairs at the forward left door. Press Enter at the bottom.";
        else if(!dynamics_.ground().onGround)settings_.objective=std::string("Fly to ")+regionAirports()[settings_.destinationAirport].code+". Follow the route on the map, land, stop, shut down and park.";
        else if(settings_.worldPosition.x<500 && settings_.worldPosition.z> -1800 && settings_.worldPosition.z<1800)
            settings_.objective=settings_.worldPosition.x>105?"Taxi west out of the hangar; follow the yellow line north/south to the runway.":"Line up toward north (-Z), flaps 1, release brakes and take off.";
        else settings_.objective="Taxi clear, stop, set idle, engine off and parking brake.";
    }
    if(crash_.active()){settings_.worldPosition=crash_.focus();settings_.objective="Aircraft crashed. Press R to reset; orbit the camera to inspect the aftermath.";settings_.interaction.clear();}
}
void Application::refreshFlightView(){
    settings_.flight=dynamics_.telemetry(flightInputs());settings_.ground=dynamics_.ground();settings_.systems=dynamics_.systems();double height=0;
    settings_.surfaceValid=surfaceAt(dynamics_.state().position,height);settings_.agl=dynamics_.state().position.y-height;
}
void Application::recordFlight(bool force){
    if(!recorder_||!settings_.flightMode)return;
    const auto& state=dynamics_.state();if(!force&&state.seconds<=lastRecord_+1e-9)return;
    refreshFlightView();recorder_->write(flightNumber_,state,settings_.flight,settings_.agl,settings_.surfaceValid,&settings_.ground,&settings_.systems);lastRecord_=state.seconds;
}
SmokeEmitter Application::smokeEmitter() const {
    SmokeEmitter emitter;
    emitter.pose=settings_.flightMode?physicalPose():aircraft_.pose();
    emitter.velocity=settings_.flightMode?glm::vec3(dynamics_.state().velocity):glm::vec3(0);
    emitter.wind=weatherSample_.wind;
    emitter.engines=aircraftFleet()[activeAircraft_].engines;emitter.throttle=settings_.throttle;emitter.transport=dynamics_.parameters().transport();
    emitter.fighter=activeAircraft_==4;emitter.customExhaust=true;emitter.exhaust=fleetExhausts(activeAircraft_);
    emitter.engineOn=(settings_.flightMode?settings_.engineOn:aircraft_.propellerRunning) && settings_.stoppedReason.empty();
    return emitter;
}
void Application::respawnFlight(const std::string& scenario){
    settings_.sceneryInspection=false;
    smoke_.reset();crash_.reset();dynamics_.world().clearDamage();weatherSeconds_=0;weatherDrift_={0,0,0};
    weatherSample_=sampleWeather(settings_.weather,weatherSeconds_,glm::vec3(0));
    dynamics_.setWind(glm::dvec3(weatherSample_.wind));
    scenario_=scenario;course_.reset();journey_.reset();
    glm::vec3 airportOffset(0);
    if(!options_.classicWorld){
        const auto airportIndex=settings_.destinationPractice?settings_.destinationAirport:settings_.departureAirport;
        const auto& a=regionAirports()[airportIndex];
        airportOffset={a.centre.x,a.elevation,a.centre.y};
        dynamics_.spawnAtAirport(scenario,airportIndex);
        if(scenario=="hangar"){auto state=dynamics_.state();const auto stand=fleetPose(activeAircraft_,airportIndex);state.position=stand.position;state.orientation=stand.rotation;dynamics_.setState(state);}
    }else dynamics_.spawn(scenario);
    player_.setAircraftContext(activeAircraft_,settings_.destinationPractice?settings_.destinationAirport:settings_.departureAirport);
    settings_.destinationPractice=false;
    if(scenario=="hangar"){player_.reset(airportOffset);if(!options_.classicWorld&&activeAircraft_!=0){const auto stand=fleetStand(activeAircraft_);player_.place(airportOffset+glm::vec3(118,.015f,stand.z+2.5f));}}else player_.seat();const auto start=dynamics_.initialInputs();
    camera_.setAirframe(dynamics_.parameters().transport(),glm::vec3(dynamics_.parameters().bodyScale),aircraftFleet()[activeAircraft_].door);
    if(!options_.demoCrash.empty()){
        player_.seat();auto state=dynamics_.state();state.angularVelocity={0,0,0};state.seconds=0;
        if(options_.demoCrash=="building"){
            const auto tower=regionTowns()[0]+glm::vec2(73,52);state.position={tower.x,terrain_.sample(tower.x,tower.y).height+150,tower.y+100};state.velocity={0,-1,-78};state.orientation={1,0,0,0};
        }else if(options_.demoCrash=="water"){
            state.position={18000,80,20000};state.velocity={0,-25,-78};state.orientation=glm::angleAxis(glm::radians(-12.),glm::dvec3(1,0,0));
        }else{
            const glm::dvec2 point=terrain_.expanded()?glm::dvec2(-14500,-7700):glm::dvec2(-650,340);
            const auto ground=dynamics_.world().sample(point.x,point.y);state.position={point.x,ground.height+100,point.y};state.velocity={25,-42,-30};state.orientation=glm::angleAxis(glm::radians(-38.),glm::dvec3(1,0,0));
        }
        state.engineSpool=0;dynamics_.setState(state);camera_.setMode(CameraMode::Orbit);
    }
    pilot_.reset();settings_.parkingBrake=scenario=="runway"||scenario=="hangar";settings_.pilotPhase.clear();
    settings_.throttle=static_cast<float>(start.throttle);settings_.trim=settings_.spawnTrim=static_cast<float>(start.trim);settings_.engineOn=start.engineOn;
    if(!options_.demoCrash.empty()){settings_.engineOn=false;settings_.throttle=0;}
    settings_.stoppedReason.clear();aircraft_.resetFlightPose(physicalPose(),dynamics_.systems().gear>.5);aircraft_.flapDetent=scenario=="approach"?(dynamics_.parameters().transport()?2:1):0;aircraft_.applyGroundVisuals(dynamics_.systems());aircraft_.propellerRunning=settings_.engineOn;
    camera_.resetView();camera_.cockpitPitch=activeAircraft_==3?-8.f:-10.f;if(dynamics_.parameters().transport()){camera_.orbitDistance=75;camera_.chaseDistance=80;camera_.cockpitPitch=-10;}clock_.clear();++flightNumber_;lastRecord_=-1;nextRecord_=.2;
    refreshFlightView();refreshGameplay();recordFlight();
    log::info("Aircraft spawn: scenario="+scenario+", TAS="+std::to_string(settings_.flight.tas)+" m/s, altitude="+std::to_string(settings_.flight.altitudeMSL)+" m MSL");
}
int Application::run() {
    using Clock=std::chrono::steady_clock;
    FramePacing pacing;std::vector<FrameSample> profile;
    if(!options_.profile.empty())profile.resize(10000);
    std::uint64_t profileFrames=0;
    auto last=Clock::now();int rendered=0;double lastDropped=0,lastDropWarning=-10;bool boardingDemoCaptured=false;
    glm::vec3 previousEye(0);CameraMode previousCameraMode=camera_.mode();bool haveEye=false,wasAdaptive=settings_.automaticQuality;
    double smoothedSeconds=1.0/60.0;bool appliedVsync=settings_.vsync;
    std::vector<double> measuredFrames;
    const bool syncStages=options_.benchmarkFrames>0&&std::getenv("AEROVISTA_PROFILE_SYNC");
    if(syncStages)log::info("PROFILE_SYNC_STAGES: GPU completion per render stage; diagnostic only");
    if(options_.benchmarkFrames)log::info("BENCHMARK: 30 warm-up frames excluded; measured wall time includes GPU completion; VSync disabled");
    while(!window_->closing()) {
        const auto now=Clock::now();double elapsed=std::chrono::duration<double>(now-last).count();last=now;
        const double framePeriod=elapsed;
        if(options_.frames>0||options_.benchmarkFrames>0)elapsed=1.0/60.0;
        input_.beginFrame();glfwPollEvents();int width=0,height=0;window_->size(width,height);
        if(width==0||height==0){clock_.clear();glfwWaitEventsTimeout(.05);last=Clock::now();continue;}
        if(panel_)panel_->begin();
        const bool uiKeys=panel_&&panel_->wantsKeyboard(),uiMouse=panel_&&panel_->wantsMouse();
        const bool active=options_.hidden||rendered==0||window_->focused();const bool previousMode=settings_.flightMode,previousDemo=settings_.demoCircuit;PoseCommands commands;glm::vec2 walkInput(0);bool sprint=false;double throttleAxis=0,trimAxis=0;
        auto pressed=[&](const std::string& name){return controls_.pressed(input_,name);};
        auto axis=[&](const std::string& plus,const std::string& minus){return static_cast<float>(controls_.held(input_,plus))-static_cast<float>(controls_.held(input_,minus));};
        bool capture=false;
        if(!uiKeys&&active){
            if(pressed("quit"))window_->close();
            if(pressed("toggle_smoke"))settings_.smoke.enabled=!settings_.smoke.enabled;
            if(pressed("toggle_fog"))time_.fogEnabled=!time_.fogEnabled;
            if(pressed("cycle_shadows"))settings_.shadowQuality=(settings_.shadowQuality+1)%3;
            if(pressed("shadow_debug"))settings_.shadowDebug=!settings_.shadowDebug;
            if(pressed("toggle_model"))settings_.importedModel=!settings_.importedModel;
            if(pressed("toggle_panel"))settings_.showPanel=!settings_.showPanel;
            if(pressed("toggle_wireframe"))settings_.wireframe=!settings_.wireframe;
            if(pressed("toggle_axes"))settings_.axes=!settings_.axes;
            if(pressed("toggle_textures"))settings_.textures=!settings_.textures;
            if(pressed("toggle_lighting"))settings_.lighting=!settings_.lighting;
            if(pressed("toggle_normals"))settings_.normals=!settings_.normals;
            if(pressed("toggle_lights"))settings_.aircraftLights=!settings_.aircraftLights;
            if(pressed("toggle_cycle"))time_.cycling=!time_.cycling;
            if(pressed("pause"))settings_.paused=!settings_.paused;
            if(!player_.onFoot()){
                if(pressed("propeller")){if(settings_.flightMode)settings_.engineOn=!settings_.engineOn;else aircraft_.propellerRunning=!aircraft_.propellerRunning;}
                if(pressed("toggle_flight")){settings_.flightMode=!settings_.flightMode;settings_.paused=false;}
                if(settings_.flightMode){
                    throttleAxis=axis("throttle_up","throttle_down");trimAxis=axis("trim_up","trim_down");
                    if(pressed("throttle_idle"))settings_.throttle=0;
                    if(pressed("throttle_full"))settings_.throttle=1;
                    if(pressed("trim_reset"))settings_.trim=settings_.spawnTrim;
                }
                if(pressed("gear"))aircraft_.gearUp=!aircraft_.gearUp;
                if(pressed("parking_brake"))settings_.parkingBrake=!settings_.parkingBrake;
                if(pressed("toggle_demo"))settings_.demoCircuit=!settings_.demoCircuit;
                if(pressed("flaps"))aircraft_.flapDetent=(aircraft_.flapDetent+1)%3;
            }
            if(pressed("reset")){if(settings_.flightMode){settings_.paused=false;respawnFlight(scenario_);}else{camera_.resetView();aircraft_.reset();smoke_.reset();clock_.clear();}}
            if(!player_.onFoot()&&!crash_.active()){
                if(pressed("camera_cockpit"))camera_.setMode(CameraMode::Cockpit);
                if(pressed("camera_chase"))camera_.setMode(CameraMode::Chase);
                if(pressed("camera_orbit"))camera_.setMode(CameraMode::Orbit);
                if(pressed("camera_window"))camera_.setMode(CameraMode::WindowSeat);
                if(pressed("camera_hud"))camera_.setMode(CameraMode::Hud);
            }
            if(pressed("reload_controls"))settings_.reloadRequested=true;
            capture=pressed("screenshot");
            const float dt=static_cast<float>(std::min(elapsed,.1));
            if(player_.onFoot()&&!crash_.active()){
                walkInput={axis("orbit_right","orbit_left"),axis("throttle_up","throttle_down")};
                sprint=controls_.held(input_,"walk_sprint");
                player_.look(axis("yaw_right","yaw_left")*65*dt,axis("view_up","view_down")*50*dt);
            }else{
                const bool interior=camera_.mode()==CameraMode::Cockpit||camera_.mode()==CameraMode::Hud||camera_.mode()==CameraMode::WindowSeat;
                camera_.turn(axis("orbit_right","orbit_left")*(interior?-50.f:50.f)*dt,axis("view_up","view_down")*35.f*dt);
                camera_.zoom(axis("zoom_out","zoom_in")*12.f*dt);
                commands={axis("pitch_up","pitch_down"),axis("roll_right","roll_left"),axis("yaw_right","yaw_left"),axis("raise_aircraft","lower_aircraft")};
            }
            if(pressed("interact")&&settings_.flightMode)settings_.interactRequested=true;
        }
        if(!uiMouse&&active){
            if(controls_.held(input_,"look_drag")){
                const bool inside=camera_.mode()==CameraMode::Cockpit||camera_.mode()==CameraMode::Hud||camera_.mode()==CameraMode::WindowSeat;
                const float sensitivity=inside?controls_.lookSensitivity:controls_.orbitSensitivity;
                const float vertical=static_cast<float>(input_.mouseDy())*sensitivity*(inside?-1.f:1.f)*(controls_.invertLookY?-1.f:1.f);
                if(player_.onFoot()&&!crash_.active())player_.look(static_cast<float>(input_.mouseDx())*controls_.lookSensitivity,
                                               -static_cast<float>(input_.mouseDy())*controls_.lookSensitivity*(controls_.invertLookY?-1.f:1.f));
                else camera_.turn(-static_cast<float>(input_.mouseDx())*sensitivity,vertical);
            }
            camera_.zoom(-static_cast<float>(input_.scroll())*1.2f);
        }
        settings_.brakesHeld=!player_.onFoot()&&!uiKeys&&active&&controls_.held(input_,"brakes");
        if(settings_.flightMode)refreshFlightView();
        refreshGameplay();
        if(panel_)panel_->draw(settings_,camera_,aircraft_,controls_,metrics_,driver_,controlsStatus_,time_,terrain_);
        if(previousDemo!=settings_.demoCircuit&&settings_.demoCircuit){settings_.departureAirport=0;settings_.flightMode=true;settings_.spawnRequest=5;settings_.paused=false;}
        if(settings_.aircraftRequest>=0){if(!settings_.flightMode){settings_.flightMode=true;settings_.spawnRequest=7;settings_.paused=false;}selectAircraft(settings_.aircraftRequest,player_.onFoot());settings_.aircraftRequest=-1;}
        if(previousMode!=settings_.flightMode||settings_.spawnRequest){
            if(settings_.flightMode){const char* names[]={"cruise","glide","stall","banked","runway","approach","hangar"};respawnFlight(settings_.spawnRequest?names[std::clamp(settings_.spawnRequest-1,0,6)]:"runway");}
            else{player_.seat();settings_.stoppedReason.clear();crash_.reset();smoke_.reset();clock_.clear();}
            settings_.spawnRequest=0;commands={};walkInput={0,0};throttleAxis=trimAxis=0;
        }
        if(settings_.interactRequested){
            settings_.interactRequested=false;
            if(player_.onFoot()&&!player_.boarding()&&!options_.classicWorld){
                int nearest=-1,airport=0;float distance=48;
                for(int a=0;a<6;++a)for(int f=0;f<int(aircraftFleet().size());++f){if(f==activeAircraft_&&a==settings_.departureAirport)continue;const auto p=fleetPose(f,a).position;const float d=glm::length(glm::vec2(p.x-player_.feet().x,p.z-player_.feet().z));if(d<distance){distance=d;nearest=f;airport=a;}}
                if(nearest>=0){settings_.departureAirport=airport;selectAircraft(nearest,true);}
            }
            const auto parked=parkedState(dynamics_,settings_.parkingBrake,settings_.engineOn,settings_.throttle);
            if(player_.interact(physicalPose(),parked,dynamics_.world())){
                log::info(player_.boarding()?"Player climbing boarding stairs":player_.onFoot()?"Player exited aircraft":"Player boarded aircraft");
                if(!player_.onFoot())camera_.setMode(CameraMode::Cockpit);
            }else log::info("Player interaction: "+player_.message());
            walkInput={0,0};commands={};throttleAxis=trimAxis=0;
        }
        if(player_.onFoot()){
            settings_.engineOn=false;settings_.throttle=0;settings_.parkingBrake=true;settings_.demoCircuit=false;
        }
        if(settings_.resetWeather){weatherSeconds_=0;weatherDrift_={0,0,0};settings_.resetWeather=false;}
        weatherSample_=sampleWeather(settings_.weather,weatherSeconds_,aircraft_.pose().position);
        if(settings_.flightMode)dynamics_.setWind(glm::dvec3(weatherSample_.wind));
        if(settings_.worldView&&!settings_.flightMode){
            settings_.sceneryInspection=settings_.worldView>=2;
            auto p=aircraft_.pose();p.rotation={1,0,0,0};p.scale=glm::vec3(1);camera_.resetView();
            if(settings_.worldView==1){p.position={0,1.12f,0};}
            else if(settings_.worldView==2){p.position=terrain_.expanded()?glm::vec3(12500,terrain_.sample(12500,0).height+100,0):glm::vec3(1000,terrain_.sample(1000,90).height+65,90);camera_.orbitDistance=110;camera_.orbitPitch=12;camera_.orbitYaw=-95;}
            else if(settings_.worldView==3){p.position=terrain_.expanded()?glm::vec3(-4500,terrain_.sample(-4500,-5000).height+200,-5000):glm::vec3(-650,terrain_.sample(-650,340).height+65,340);camera_.orbitDistance=250;camera_.orbitPitch=12;camera_.orbitYaw=-35;}
            else if(settings_.worldView==5){p.position={0,500,0};camera_.orbitDistance=125000;camera_.orbitPitch=78;camera_.orbitYaw=0;}
            else if(settings_.worldView==14){p.position={175,6,-278};camera_.orbitDistance=65;camera_.orbitPitch=12;camera_.orbitYaw=-55;}
            else if(settings_.worldView==15){p.position={1550,terrain_.sample(1550,450).height+65,450};camera_.orbitDistance=1000;camera_.orbitPitch=20;camera_.orbitYaw=-70;}
            else if(settings_.worldView==16){const auto h=terrain_.sample(34,900).height;p.position={34,h+.45f,900};camera_.orbitDistance=5.5f;camera_.orbitPitch=9;camera_.orbitYaw=-55;}
            else if(settings_.worldView==17){p.position=renderer_->forestLocation({-2000,3000})+glm::vec3(0,8,0);camera_.orbitDistance=90;camera_.orbitPitch=15;camera_.orbitYaw=-45;}
            else if(settings_.worldView==18){const auto t=regionTowns()[14];p.position={t.x,terrain_.sample(t.x,t.y).height+6,t.y};camera_.orbitDistance=700;camera_.orbitPitch=25;camera_.orbitYaw=-45;}
            else if(settings_.worldView>=8){const auto& a=regionAirports()[std::clamp(settings_.worldView-8,0,5)];p.position={a.centre.x,a.elevation+180,a.centre.y};camera_.orbitDistance=6500;camera_.orbitPitch=32;camera_.orbitYaw=55;}
            else if(settings_.worldView==6){const auto list=prepareBridges(terrain_);const auto bridge=list.empty()?BridgeDefinition{}:list.front();p.position={bridge.centre.x,bridge.level+50,bridge.centre.y};camera_.orbitDistance=950;camera_.orbitPitch=20;camera_.orbitYaw=45;}
            else if(settings_.worldView==7){const auto lake=inlandLake();p.position={lake.centre.x,lake.level+80,lake.centre.y};camera_.orbitDistance=4400;camera_.orbitPitch=35;camera_.orbitYaw=20;}
            else{p.position=terrain_.expanded()?glm::vec3(3500,600,-3000):glm::vec3(0,220,0);camera_.orbitDistance=terrain_.expanded()?14000.f:1500.f;camera_.orbitPitch=40;camera_.orbitYaw=40;}
            smoke_.reset();
            aircraft_.setPose(p);if(settings_.worldView!=1)camera_.setMode(CameraMode::Orbit);settings_.worldView=0;
        }
        if(settings_.reloadRequested){
            settings_.reloadRequested=false;
            try{auto replacement=Controls::load(controlsPath_);controls_=std::move(replacement);controlsStatus_="Reloaded "+controlsPath_.string();log::info(controlsStatus_);}
            catch(const std::exception& e){controlsStatus_=std::string("Reload failed; old bindings retained: ")+e.what();log::warn(controlsStatus_);}
            input_.clear();
            commands={};walkInput={0,0};throttleAxis=trimAxis=0;
        }
        if(settings_.clearSmoke){smoke_.reset();settings_.clearSmoke=false;}
        capture=capture||settings_.captureRequested;settings_.captureRequested=false;
        if(settings_.vsync!=appliedVsync){window_->setVsync(settings_.vsync);appliedVsync=settings_.vsync;}
        const auto simulationStart=Clock::now();
        metrics_.steps=0;
        if(!settings_.stoppedReason.empty()&&!crash_.active())settings_.paused=true;
        if(!settings_.paused&&active)metrics_.steps=clock_.advance(elapsed,[&](double dt){
            if(crash_.active()){
                crash_.step(static_cast<float>(dt),dynamics_.world(),weatherSample_.wind);
                worldSeconds_+=dt;weatherSeconds_+=dt;time_.advance(dt);return;
            }
            weatherSample_=sampleWeather(settings_.weather,weatherSeconds_,aircraft_.pose().position);
            if(settings_.flightMode)dynamics_.setWind(glm::dvec3(weatherSample_.wind));
            auto emitterBefore=smokeEmitter();
            if(player_.onFoot()){
                if(options_.demoBoarding&&!player_.boarding()){
                    const auto stairs=fleetBoardingStairs(activeAircraft_,physicalPose(),dynamics_.world());const auto delta=stairs.bottom()-player_.feet();
                    const auto facing=player_.direction();const float current=glm::degrees(std::atan2(facing.x,-facing.z)),target=glm::degrees(std::atan2(delta.x,-delta.z));
                    player_.look(std::remainder(target-current,360.f),0);walkInput={0,1};sprint=false;
                    if(glm::length(delta)<1){player_.interact(physicalPose(),parkedState(dynamics_,settings_.parkingBrake,settings_.engineOn,settings_.throttle),dynamics_.world());walkInput={0,0};}
                }
                player_.walk(dt,walkInput,sprint,dynamics_.world(),physicalPose());
                if(!player_.onFoot())camera_.setMode(CameraMode::Cockpit);
            }
            if(settings_.flightMode){
                if(!settings_.stoppedReason.empty())return;
                settings_.throttle=std::clamp(settings_.throttle+static_cast<float>(throttleAxis*(dynamics_.parameters().fighter?.18:.35)*dt),0.f,1.f);
                settings_.trim=std::clamp(settings_.trim+static_cast<float>(trimAxis*.08*dt),-.5f,.5f);
                const auto before=dynamics_.state();auto flight=flightInputs(commands);
                GroundControls ground;ground.gearDown=!aircraft_.gearUp;ground.flapDetent=aircraft_.flapDetent;ground.steering=commands.yaw;ground.brake=settings_.brakesHeld?1.:0.;ground.parkingBrake=settings_.parkingBrake;
                if(settings_.demoCircuit){const auto command=pilot_.update(dynamics_);flight=command.flight;ground=command.ground;settings_.throttle=static_cast<float>(flight.throttle);settings_.trim=static_cast<float>(flight.trim);settings_.engineOn=flight.engineOn;settings_.parkingBrake=ground.parkingBrake;aircraft_.gearUp=!ground.gearDown;aircraft_.flapDetent=ground.flapDetent;settings_.pilotPhase=pilot_.phase();}
                const double airspeed=glm::length(dynamics_.state().velocity-glm::dvec3(weatherSample_.wind));
                flight.disturbanceMoment=glm::dvec3(weatherSample_.angularAcceleration)*dynamics_.parameters().inertia*std::clamp(airspeed/30.,0.,1.);
                dynamics_.step(dt,flight,ground);
                if(!player_.onFoot()&&!dynamics_.ground().onGround&&!dynamics_.ground().crashed)
                    course_.advance(before.position,dynamics_.state().position);
                if(dynamics_.ground().crashed){
                    settings_.stoppedReason=dynamics_.ground().reason;settings_.engineOn=false;settings_.throttle=0;aircraft_.propellerRunning=false;
                    crash_.begin(physicalPose(),glm::vec3(dynamics_.ground().impactVelocity),dynamics_.ground(),dynamics_.parameters().transport());
                    smoke_.reset();camera_.beginCrashView(crash_.cameraTarget(),activeAircraft_==3?20.f:activeAircraft_==4?30.f:activeAircraft_==2?110.f:80.f);
                    log::info("Crash sequence: "+settings_.stoppedReason);recordFlight(true);
                }
                const auto& p=dynamics_.state().position;
                if(std::abs(p.x)>terrain_.extent()*.49f||std::abs(p.z)>terrain_.extent()*.49f||p.y-Terrain::seaLevel>6000)settings_.stoppedReason="Training boundary reached. Press R to respawn.";
                
                if(!settings_.stoppedReason.empty()&&!crash_.active()){dynamics_.setState(before);settings_.paused=true;log::info(settings_.stoppedReason);recordFlight(true);}
                const auto actual=dynamics_.state().surfaces;
                PoseCommands surfaces{static_cast<float>(actual.x+settings_.trim),static_cast<float>(actual.y),static_cast<float>(actual.z),0};
                aircraft_.propellerRunning=settings_.engineOn;
                const float power=settings_.engineOn?.2f+settings_.throttle*1.8f:static_cast<float>(std::clamp((dynamics_.telemetry(flight).tas-2)/38.,0.,1.)*.25);
                aircraft_.fixedFlightUpdate(dt,physicalPose(),surfaces,power);aircraft_.applyGroundVisuals(dynamics_.systems());
                if(dynamics_.systems().gearInhibited)aircraft_.gearUp=false;
                if(dynamics_.state().seconds+1e-9>=nextRecord_){recordFlight();nextRecord_+=.2;}
            }else aircraft_.fixedUpdate(dt,commands);
            auto emitterAfter=smokeEmitter();
            if(!settings_.flightMode)emitterAfter.velocity=emitterBefore.velocity=(emitterAfter.pose.position-emitterBefore.pose.position)/static_cast<float>(dt);
            smoke_.step(static_cast<float>(dt),emitterBefore,emitterAfter,settings_.smoke);
            weatherDrift_+=weatherSample_.wind*static_cast<float>(dt);weatherSeconds_+=dt;
            time_.advance(dt);worldSeconds_+=dt;
        });
        else{
            clock_.clear();
            if(settings_.flightMode)aircraft_.fixedFlightUpdate(0,physicalPose(),{},0);else aircraft_.fixedUpdate(0);
        }
        if(clock_.droppedSeconds()>lastDropped+.05&&worldSeconds_-lastDropWarning>=1){log::warn("Catch-up budget reached; surplus accumulated time discarded");lastDropped=clock_.droppedSeconds();lastDropWarning=worldSeconds_;}
        const auto simulationEnd=Clock::now();
        aircraft_.prepareRender(static_cast<float>(clock_.alpha()));
        if(crash_.active())camera_.crashView(crash_.cameraTarget(),static_cast<float>(elapsed),dynamics_.world());
        else if(player_.onFoot()){const auto aircraftPose=physicalPose();camera_.thirdPersonView(player_.feet(settings_.paused?1.f:static_cast<float>(clock_.alpha())),player_.direction(),static_cast<float>(elapsed),dynamics_.world(),dynamics_.parameters().transport()?&aircraftPose:nullptr);}
        else {
            auto anchor=aircraft_.cockpitAnchor();
            if(*aircraftFleet()[activeAircraft_].cockpit){
                anchor=aircraft_.renderedPose();anchor.position+=anchor.rotation*(glm::vec3(aircraftFleet()[activeAircraft_].eyeX,aircraftFleet()[activeAircraft_].eyeY,aircraftFleet()[activeAircraft_].eyeZ)*glm::vec3(dynamics_.parameters().bodyScale));
            }
            camera_.update(static_cast<float>(std::min(elapsed,.1)),aircraft_.renderedPose(),anchor);
        }
        const auto vp=camera_.viewProjection(width,height);
        RenderFrame frame;frame.viewProjection=vp;frame.view=camera_.view();frame.eye=camera_.eye();frame.environment=weatherEnvironment(time_.evaluate(),settings_.weather);
        frame.projection=camera_.projection(width,height);frame.preciseEye=camera_.preciseEye();frame.hasProjection=true;
        const auto cameraDelta=frame.eye-previousEye;
        if(haveEye&&!settings_.paused&&previousCameraMode==camera_.mode()&&elapsed>.0001&&glm::length(cameraDelta)<8){
            frame.cameraVelocity=cameraDelta/static_cast<float>(elapsed);const float speed=glm::length(frame.cameraVelocity);if(speed>200)frame.cameraVelocity*=200.f/speed;
        }
        previousEye=frame.eye;previousCameraMode=camera_.mode();haveEye=true;
        frame.weather=settings_.weather;frame.actualWind=weatherSample_.wind;frame.weatherDrift=weatherDrift_;
        frame.weatherSeconds=weatherSeconds_;frame.culling=settings_.culling;frame.runwayLights=settings_.runwayLights;frame.strobes=settings_.strobes;frame.aircraft=aircraft_.renderedPose();frame.seconds=worldSeconds_;
        frame.engineOn=settings_.engineOn;frame.throttle=static_cast<float>(dynamics_.parameters().transport()?dynamics_.state().engineSpool:settings_.throttle);frame.fleetIndex=activeAircraft_;frame.departureAirport=player_.homeAirport();frame.windowSeat=!player_.onFoot()&&camera_.mode()==CameraMode::WindowSeat;
        frame.transport=dynamics_.parameters().transport();frame.gearFraction=static_cast<float>(dynamics_.systems().gear);
        frame.pilotVisible=player_.onFoot();frame.pilotFeet=player_.feet(settings_.paused?1.f:static_cast<float>(clock_.alpha()));frame.pilotDirection=player_.walkingDirection();frame.pilotStride=player_.stride();frame.pilotMovement=player_.movement();
        frame.crash=crash_.active()?&crash_:nullptr;
        frame.aircraftVisible=!settings_.sceneryInspection&&!crash_.active();
        if(aircraftFleet()[activeAircraft_].stairs&&frame.aircraftVisible&&Player::exitBlocker(parkedState(dynamics_,settings_.parkingBrake,settings_.engineOn,settings_.throttle)).empty()){
            const auto stairs=fleetBoardingStairs(activeAircraft_,frame.aircraft,dynamics_.world());frame.stairsVisible=stairs.valid;frame.stairsRoot=stairs.root;frame.stairsHeight=stairs.height;
            if(frame.pilotVisible&&frame.pilotFeet.y>stairs.platform().y-.4f)frame.pilotDuck=glm::smoothstep(BoardingStairs::doorX-1.15f,BoardingStairs::doorX-.45f,stairs.local(frame.pilotFeet).x);
        }
        if(frame.pilotVisible){float tread=0;frame.pilotClimbing=player_.stairSurface(frame.pilotFeet,dynamics_.world(),frame.aircraft,tread);
            if(frame.pilotClimbing){const auto right=glm::cross(frame.pilotDirection,glm::vec3(0,1,0));
                for(int foot=0;foot<2;++foot){const auto cycle=humanFootCycle(frame.pilotStride+foot*glm::pi<float>(),true);const auto at=frame.pilotFeet+frame.pilotDirection*cycle.x+right*(foot==0?-.11f:.11f);
                    if(player_.stairSurface(at,dynamics_.world(),frame.aircraft,tread))frame.pilotSupport[foot]=std::clamp(tread-frame.pilotFeet.y,-.32f,.32f);}
            }
        }
        frame.groundEquipment=activeAircraft_==3&&player_.onFoot()&&dynamics_.ground().onGround&&settings_.parkingBrake&&!settings_.engineOn&&glm::distance(frame.aircraft.position,fleetPose(activeAircraft_,player_.homeAirport()).position)<3.f;
        const auto telemetry=dynamics_.telemetry(flightInputs());
        frame.cockpit.pitch=dynamics_.state().surfaces.x;frame.cockpit.roll=dynamics_.state().surfaces.y;frame.cockpit.yaw=dynamics_.state().surfaces.z;
        frame.cockpit.throttle=settings_.throttle;frame.cockpit.spool=frame.throttle;frame.cockpit.gear=dynamics_.systems().gear;frame.cockpit.flaps=dynamics_.systems().flaps;
        frame.cockpit.trim=settings_.trim;frame.cockpit.flapLever=aircraft_.flapDetent*.5f;frame.cockpit.gearDown=!aircraft_.gearUp;frame.cockpit.engineOn=settings_.engineOn;frame.cockpit.parkingBrake=settings_.parkingBrake;frame.cockpit.lights=settings_.aircraftLights;
        frame.flightData={telemetry.tas*1.94384449,telemetry.altitudeMSL*3.28084,glm::radians(telemetry.pitchDeg),glm::radians(telemetry.bankDeg)};
        frame.navigationData={telemetry.headingDeg,frame.transport?frame.throttle:settings_.engineOn?frame.throttle:0.f,journey_.bearing(dynamics_.state().position),journey_.distance(dynamics_.state().position)};
        frame.wireframe=settings_.wireframe;frame.textures=settings_.textures;frame.lighting=settings_.lighting;frame.normals=settings_.normals;frame.aircraftLights=settings_.aircraftLights;
        renderer_->setRenderScale(settings_.renderScale);
        renderer_->setAntialiasing(settings_.msaa);renderer_->setFXAA(settings_.fxaa);settings_.actualMSAA=renderer_->samples();
        if(settings_.importedModel&&!modelAttempted_){modelAttempted_=true;settings_.modelAvailable=renderer_->loadAircraftModel(modelPath_);settings_.modelAsset=renderer_->models().asset();settings_.modelStatus=renderer_->models().status();settings_.modelCpuLoads=renderer_->models().cpuLoads();settings_.modelCpuHits=renderer_->models().cpuHits();settings_.modelUploads=renderer_->models().uploads();settings_.modelTextures=renderer_->models().textures();}
        const auto placement=glm::translate(glm::mat4(1),settings_.modelOffset)*glm::rotate(glm::mat4(1),glm::radians(settings_.modelYaw),glm::vec3(0,1,0))*glm::scale(glm::mat4(1),glm::vec3(settings_.modelScale))*fleetModelTransform(activeAircraft_);
        const bool imported = settings_.importedModel && settings_.modelAvailable;
        const auto shadowStart=Clock::now();renderer_->profileBegin(!options_.profile.empty()||settings_.automaticQuality);
        renderer_->shadowPass(frame, static_cast<ShadowQuality>(settings_.shadowQuality), settings_.shadowBias,
                              settings_.shadowDebug, aircraft_, imported, placement, settings_.modelAnimate, settings_.modelClip);
        const auto shadowEnd=Clock::now();
        std::array<double,8> renderStages{};auto passStart=Clock::now();
        const auto pass=[&](int index){if(options_.profile.empty())return;if(syncStages)glFinish();const auto end=Clock::now();renderStages[index]=std::chrono::duration<double,std::milli>(end-passStart).count();passStart=end;};
        if (renderer_->depthView()) {
            renderer_->showDepthMap(width, height);
        } else {
            renderer_->begin(width,height,frame);renderer_->terrain();pass(0);renderer_->water();pass(1);renderer_->airport();renderer_->scenery();pass(2);renderer_->forests();renderer_->grassDetails();pass(3);
            renderer_->pilot();renderer_->people();
            renderer_->boardingVehicle();
            renderer_->wreck();pass(4);
            if(settings_.surfaceMarker){const auto& p=aircraft_.renderedPose().position;const auto ground=terrain_.sample(p.x,p.z);renderer_->draw(Shape::Sphere,pose({p.x,ground.height+.12f,p.z},{.4f,.12f,.4f}),{.04f,1,.1f},8,1);}
            if(frame.aircraftVisible&&(player_.onFoot()||!camera_.hidesAircraft())){
                if(imported&&(player_.onFoot()||!camera_.interior())){renderer_->importedAircraft(aircraft_,placement,settings_.modelAnimate,settings_.modelClip,settings_.modelNode,settings_.modelAxes);}
                else if((frame.transport||activeAircraft_==4)&&!player_.onFoot()&&camera_.interior()){ /* body-local cockpit pass follows world effects */ }
                else if(frame.transport||activeAircraft_==4)renderer_->transportFallback(!player_.onFoot()&&camera_.interior());
                else if(player_.onFoot()||!camera_.interior())aircraft_.draw(*renderer_,false);
            }
            if(frame.aircraftVisible&&(player_.onFoot()||(!camera_.interior()&&!camera_.hidesAircraft())))renderer_->aircraftLamps(imported,placement);
            if(settings_.showGates&&settings_.flightMode)renderer_->checkpointGates(course_);
            if(settings_.axes){
                renderer_->axes(glm::translate(glm::mat4(1),glm::vec3(-6,.08f,3)),2.5f);
                const auto& pose=aircraft_.renderedPose();renderer_->axes(glm::translate(glm::mat4(1),pose.position)*glm::mat4_cast(pose.rotation),2.f);
                if(aircraft_.selectedNode!=aircraft_.root())renderer_->axes(aircraft_.selectedFrame(),.9f);
            }
            pass(5);renderer_->transparency(smoke_,settings_.paused?1.f:static_cast<float>(clock_.alpha()));pass(6);
            if(!crash_.active()&&!player_.onFoot()&&camera_.interior()){
                const auto eye=fleetCockpitEye(activeAircraft_);
                const auto local=camera_.cockpitProjection(width,height,eye);
                if(*aircraftFleet()[activeAircraft_].cockpit)renderer_->transportCockpit(local,eye,false,&aircraft_);
                else renderer_->trainerCockpit(local,eye,aircraft_);
            }
            renderer_->finish();pass(7);
        }
        if(panel_)panel_->render();
        renderer_->profileEnd();const auto renderEnd=Clock::now();
        const GLenum error=glGetError();if(error!=GL_NO_ERROR){log::error("OpenGL error "+std::to_string(error));throw std::runtime_error("OpenGL reported an error; see log");}
        ++rendered;
        if(options_.demoBoarding&&!options_.screenshot.empty()&&!boardingDemoCaptured&&player_.boarding()&&player_.feet().y-frame.aircraft.position.y> -1.6f){
            renderer_->screenshot(options_.screenshot.parent_path()/(options_.screenshot.stem().string()+"-stairs.png"),width,height);boardingDemoCaptured=true;
        }
        if(capture)renderer_->screenshot(std::filesystem::path("captures")/("expansion-"+std::to_string(++captureNumber_)+".png"),width,height);
        if(options_.frames>0&&rendered>=options_.frames&&!options_.screenshot.empty())renderer_->screenshot(options_.screenshot,width,height);
        const auto presentStart=Clock::now();window_->swap();if(rendered==1&&!options_.hidden)window_->show();
        if(options_.benchmarkFrames)glFinish(); // Only benchmark: include submitted GPU work.
        const double wallSeconds=std::chrono::duration<double>(Clock::now()-now).count();
        if(options_.benchmarkFrames&&rendered>30)measuredFrames.push_back(wallSeconds*1000.);
        const auto sampleEnd=Clock::now();auto ms=[](auto a,auto b){return std::chrono::duration<double,std::milli>(b-a).count();};
        FrameSample sample{wallSeconds*1000,ms(now,simulationStart),ms(simulationStart,simulationEnd),ms(shadowStart,shadowEnd),ms(shadowEnd,renderEnd),ms(presentStart,sampleEnd),renderer_->gpuMilliseconds()};sample.render=renderStages;
        if(rendered>30){pacing.observe(sample);}
        metrics_.p95Ms=pacing.p95();metrics_.p99Ms=pacing.p99();metrics_.maxMs=pacing.maximum();metrics_.hitches=pacing.hitches();metrics_.gpuMs=sample.gpu;
        if(!profile.empty()){profile[profileFrames%profile.size()]=sample;++profileFrames;}
        smoothedSeconds=smoothedSeconds*.90+std::max(rendered>1?framePeriod:wallSeconds,.000001)*.10;
        metrics_.fps=static_cast<float>(1.0/smoothedSeconds);metrics_.frameMs=static_cast<float>(smoothedSeconds*1000);
        metrics_.ticks=clock_.ticks();metrics_.fixedHz=config_.fixedHz;metrics_.alpha=clock_.alpha();metrics_.dropped=clock_.droppedSeconds();
        settings_.actualWind=weatherSample_.wind;settings_.rainVisible=renderer_->rainVisible();
        settings_.smokeAlive=smoke_.alive();settings_.smokeDropped=smoke_.dropped();
        metrics_.sceneWidth=renderer_->sceneWidth();metrics_.sceneHeight=renderer_->sceneHeight();metrics_.visibleChunks=renderer_->visibleChunks();metrics_.totalChunks=renderer_->terrainChunks();
        metrics_.drawCalls=renderer_->drawCalls();metrics_.triangles=renderer_->triangles();
        if(settings_.automaticQuality){
            if(!wasAdaptive)adaptive_.reset(settings_.softwareRenderer,settings_.renderScale);
            const double cost=sample.gpu>0?sample.gpu:sample.shadows+sample.world+sample.simulation;
            settings_.renderScale=adaptive_.update(cost,wallSeconds);
        }
        wasAdaptive=settings_.automaticQuality;

        if(options_.frames>0&&rendered>=options_.frames)break;
        if(options_.benchmarkFrames>0&&rendered>=options_.benchmarkFrames+30)break;
    }
    if(!options_.profile.empty()){
        if(!options_.profile.parent_path().empty())std::filesystem::create_directories(options_.profile.parent_path());
        std::ofstream file(options_.profile);if(!file)throw std::runtime_error("Cannot write frame profile: "+options_.profile.string());
        file<<"frame,total_ms,events_ui_ms,simulation_ms,shadow_ms,world_ui_ms,present_ms,gpu_ms,terrain_ms,water_ms,scenery_ms,vegetation_ms,people_ms,aircraft_ms,transparency_ms,cockpit_post_ms\n";
        const auto count=std::min<std::uint64_t>(profileFrames,profile.size()),start=profileFrames-count;
        for(std::uint64_t i=start;i<profileFrames;++i){const auto& s=profile[i%profile.size()];file<<i<<','<<s.total<<','<<s.events<<','<<s.simulation<<','<<s.shadows<<','<<s.world<<','<<s.present<<','<<s.gpu;for(double value:s.render)file<<','<<value;file<<'\n';}
        log::info("Frame profile saved: "+options_.profile.string());
    }
    log::info("Frame pacing: p95_ms="+std::to_string(pacing.p95())+", p99_ms="+std::to_string(pacing.p99())+", max_ms="+std::to_string(pacing.maximum())+", frames_over_50ms="+std::to_string(pacing.hitches()));
    recordFlight();
    log::info(std::string("Player on_foot=")+(player_.onFoot()?"yes":"no")+", gates="+std::to_string(course_.next())+"/"+std::to_string(course_.gates().size()));
    log::info("Weather seed="+std::to_string(settings_.weather.seed)+", weather_seconds="+std::to_string(weatherSeconds_)+", rain_visible="+std::to_string(renderer_->rainVisible())+", terrain_cells="+std::to_string(terrain_.cells()));
    log::info("Smoke pool: alive="+std::to_string(smoke_.alive())+", capacity="+std::to_string(smoke_.capacity())+", dropped="+std::to_string(smoke_.dropped()));
    if(settings_.flightMode){refreshFlightView();log::info("Flight summary: seconds="+std::to_string(settings_.flight.seconds)+", TAS="+std::to_string(settings_.flight.tas)+", altitude_MSL="+std::to_string(settings_.flight.altitudeMSL)+", mode="+scenario_);}
    if(!measuredFrames.empty()){
        double total=0;for(double ms:measuredFrames)total+=ms;std::sort(measuredFrames.begin(),measuredFrames.end());
        const double mean=total/measuredFrames.size(),p95=measuredFrames[static_cast<std::size_t>((measuredFrames.size()-1)*.95)];
        std::ostringstream report;report<<std::fixed<<std::setprecision(2)<<"BENCHMARK_RESULT quality="<<settings_.quality<<" scale="<<settings_.renderScale
            <<" scene="<<metrics_.sceneWidth<<"x"<<metrics_.sceneHeight<<" frames="<<measuredFrames.size()<<" mean_ms="<<mean<<" p95_ms="<<p95<<" fps="<<1000./mean
            <<" triangles="<<metrics_.triangles<<" draw_calls="<<metrics_.drawCalls<<" visible_chunks="<<metrics_.visibleChunks<<"/"<<metrics_.totalChunks;
        log::info(report.str());
    }
    log::info("Clean shutdown: frames="+std::to_string(rendered)+", simulation ticks="+std::to_string(clock_.ticks())+", camera="+cameraName(camera_.mode())+", draw calls="+std::to_string(metrics_.drawCalls));return 0;
}
}
