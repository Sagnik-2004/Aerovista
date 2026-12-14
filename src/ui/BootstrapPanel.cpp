#include <glad/gl.h>
#include "ui/BootstrapPanel.hpp"
#include "world/Region.hpp"
#include "game/Fleet.hpp"
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <stdexcept>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cmath>

namespace av {
BootstrapPanel::BootstrapPanel(GLFWwindow* w) {
    IMGUI_CHECKVERSION();ImGui::CreateContext();ImGui::GetIO().IniFilename=nullptr;
    ImGui::StyleColorsDark();auto& s=ImGui::GetStyle();s.WindowRounding=7;s.FrameRounding=4;s.WindowPadding={16,14};s.ItemSpacing={9,10};
    s.Colors[ImGuiCol_WindowBg]={.025f,.055f,.085f,.96f};
    s.Colors[ImGuiCol_FrameBg]={.08f,.13f,.18f,1};
    s.Colors[ImGuiCol_Button]={.06f,.26f,.29f,1};
    s.Colors[ImGuiCol_ButtonHovered]={.06f,.40f,.42f,1};
    s.Colors[ImGuiCol_CheckMark]={.19f,.80f,.73f,1};
    s.Colors[ImGuiCol_SliderGrab]={.19f,.72f,.67f,1};
    if(!ImGui_ImplGlfw_InitForOpenGL(w,true)) { ImGui::DestroyContext();throw std::runtime_error("ImGui GLFW backend initialisation failed"); }
    if(!ImGui_ImplOpenGL3_Init("#version 330 core")) { ImGui_ImplGlfw_Shutdown();ImGui::DestroyContext();throw std::runtime_error("ImGui OpenGL backend initialisation failed"); }
}
BootstrapPanel::~BootstrapPanel() { if(mapTexture_)glDeleteTextures(1,&mapTexture_);if(chartTexture_)glDeleteTextures(1,&chartTexture_);if(nightTexture_)glDeleteTextures(1,&nightTexture_);ImGui_ImplOpenGL3_Shutdown();ImGui_ImplGlfw_Shutdown();ImGui::DestroyContext(); }
void BootstrapPanel::prepareMap(const Terrain& terrain){
    if(mapTerrain_==&terrain)return;

    const auto pixels=terrain.navigationMap();
    for(int mode=0;mode<3;++mode){auto data=pixels;
        if(mode)for(std::size_t p=0;p<data.size();p+=4){const bool water=data[p+2]>data[p]*1.15f;
            for(int c=0;c<3;++c){const float value=mode==1?(water?(c==2?140:c==1?100:65):data[p+c]*.28f+155):data[p+c]*(water?.24f:.35f);data[p+c]=static_cast<unsigned char>(std::clamp(value,0.f,255.f));}}
        auto& id=mode==0?mapTexture_:mode==1?chartTexture_:nightTexture_;if(!id)glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,768,768,0,GL_RGBA,GL_UNSIGNED_BYTE,data.data());
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    }mapTerrain_=&terrain;

}
void BootstrapPanel::begin() { ImGui_ImplOpenGL3_NewFrame();ImGui_ImplGlfw_NewFrame();ImGui::NewFrame(); }
bool BootstrapPanel::wantsKeyboard() const { return ImGui::GetIO().WantCaptureKeyboard; }
bool BootstrapPanel::wantsMouse() const { return ImGui::GetIO().WantCaptureMouse; }
namespace {
void tree(const Scene& scene,NodeId node,NodeId& selected) {
    const auto& n=scene.node(node);bool children=false;
    for(NodeId id=0;id<static_cast<NodeId>(scene.size());++id)if(scene.node(id).parent==node)children=true;
    auto flags=ImGuiTreeNodeFlags_OpenOnArrow|ImGuiTreeNodeFlags_SpanAvailWidth;
    if(!children)flags|=ImGuiTreeNodeFlags_Leaf;
    if(node==selected)flags|=ImGuiTreeNodeFlags_Selected;
    if(n.parent==noNode)flags|=ImGuiTreeNodeFlags_DefaultOpen;
    const bool open=ImGui::TreeNodeEx(reinterpret_cast<void*>(static_cast<intptr_t>(node+1)),flags,"%s",n.name.c_str());
    if(ImGui::IsItemClicked())selected=node;
    if(open){for(NodeId id=0;id<static_cast<NodeId>(scene.size());++id)if(scene.node(id).parent==node)tree(scene,id,selected);ImGui::TreePop();}
}
}
namespace {
void importedTree(const ModelAsset& asset,int node,int& selected){
 const auto& n=asset.nodes[node];auto flags=ImGuiTreeNodeFlags_OpenOnArrow|ImGuiTreeNodeFlags_SpanAvailWidth;
 if(n.children.empty())flags|=ImGuiTreeNodeFlags_Leaf;
 if(node==selected)flags|=ImGuiTreeNodeFlags_Selected;
 if(n.parent<0)flags|=ImGuiTreeNodeFlags_DefaultOpen;
 const bool open=ImGui::TreeNodeEx(reinterpret_cast<void*>(static_cast<intptr_t>(node+50000)),flags,"%s",n.name.c_str());
 if(ImGui::IsItemClicked())selected=node;
 if(open){for(int child:n.children)importedTree(asset,child,selected);ImGui::TreePop();}
}
}
void BootstrapPanel::draw(PreviewSettings& state,CameraRig& camera,Aircraft& aircraft,const Controls& controls,const Metrics& m,const std::string& driver,const std::string& controlsStatus,TimeOfDay& time,const Terrain& terrain) {
    const auto size=ImGui::GetIO().DisplaySize;
    const auto fixed=ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoCollapse|ImGuiWindowFlags_NoSavedSettings;
    ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize({size.x,46});ImGui::Begin("Title",nullptr,fixed|ImGuiWindowFlags_NoScrollbar);
    ImGui::TextColored({.20f,.83f,.75f,1},"AEROVISTA");ImGui::SameLine();ImGui::TextDisabled(" / WORLD EXPANSION");
    if (state.shadowDebug && state.shadowQuality>0 && time.evaluate().sunStrength>.001f) {
        ImGui::SameLine();
        ImGui::Text("Sun depth | dark = near");
    }
    if(size.x>950){ImGui::SameLine(size.x-230);ImGui::Text("%s view",state.onFoot?"On foot":cameraName(camera.mode()));}ImGui::End();
    if(state.showPanel){
        ImGui::SetNextWindowPos({16,62});ImGui::SetNextWindowSize({324,size.y-124});
        ImGui::Begin("AeroVista inspector",nullptr,fixed);
        ImGui::TextColored({.2f,.83f,.75f,1},"AIRCRAFT LAB");
        ImGui::TextDisabled(state.flightMode?"Taxi, takeoff and landing":"Pose lab / transformations");
        if(ImGui::BeginTabBar("Inspector tabs", ImGuiTabBarFlags_FittingPolicyScroll)){
            if(ImGui::BeginTabItem("Gameplay")){
                ImGui::TextColored({.2f,.83f,.75f,1},state.ground.crashed?"CRASH AFTERMATH":state.onFoot?"PILOT ON FOOT":"PILOT SEATED");
                ImGui::TextWrapped("%s",state.objective.c_str());
                if(state.expanded){
                    ImGui::Text("%s > %s",regionAirports()[state.departureAirport].code,regionAirports()[state.destinationAirport].code);
                    auto airportCombo=[&](const char* label,int& selected){if(ImGui::BeginCombo(label,regionAirports()[selected].name)){for(int i=0;i<6;++i)if(ImGui::Selectable(regionAirports()[i].name,selected==i))selected=i;ImGui::EndCombo();}};
                    airportCombo("Departure",state.departureAirport);airportCombo("Destination",state.destinationAirport);
                    if(ImGui::Button("Start selected journey")){state.flightMode=true;state.spawnRequest=7;state.demoCircuit=false;state.paused=false;}
                    ImGui::BeginDisabled(!state.onFoot&&(!state.ground.onGround||state.flight.groundSpeed>.2||state.engineOn||!state.parkingBrake||state.throttle>.02f||state.systems.gear<.97));
                    if(ImGui::BeginCombo("Flyable aircraft",aircraftFleet()[state.aircraftIndex].name)){for(int i=0;i<int(aircraftFleet().size());++i)if(ImGui::Selectable(aircraftFleet()[i].name,state.aircraftIndex==i))state.aircraftRequest=i;ImGui::EndCombo();}ImGui::EndDisabled();
                    ImGui::Text("Destination %.1f km | bearing %03.0f",state.routeDistance*.001,state.routeHeading);
                    ImGui::TextWrapped("Aircraft: %s",aircraftFleet()[state.aircraftIndex].name);
                    const auto& destination=regionAirports()[state.destinationAirport];
                    if(state.tripComplete)ImGui::TextWrapped("ARRIVED / safely parked");
                    else ImGui::TextWrapped("%s runway: %.0f m long, elevation %.0f m MSL. Final approach toward north (-Z).",destination.code,destination.halfLength*2,destination.elevation-Terrain::seaLevel);
                    if(ImGui::Button("Practice at destination")){state.destinationPractice=true;state.spawnRequest=6;state.flightMode=true;state.demoCircuit=false;state.paused=false;}
                    prepareMap(terrain);
                    ImGui::Combo("Map view",&mapMode_,"Terrain relief\0Navigation chart\0Night chart\0");
                    const auto pos=ImGui::GetCursorScreenPos();const float side=285;const ImVec2 end(pos.x+side,pos.y+side);
                    if(mapFollow_)mapCentre_={state.worldPosition.x,state.worldPosition.z};
                    ImGui::InvisibleButton("Region map",{side,side});
                    if(ImGui::IsItemHovered()){
                        const auto& io=ImGui::GetIO();
                        if(io.MouseWheel!=0)mapZoom_=std::clamp(mapZoom_*std::pow(1.3f,io.MouseWheel),1.f,24.f);
                        const float span=terrain.extent()/mapZoom_;
                        if(ImGui::IsMouseDragging(ImGuiMouseButton_Left)){mapFollow_=false;mapCentre_-=glm::vec2(io.MouseDelta.x,io.MouseDelta.y)*(span/side);}
                        const auto world=mapCentre_+glm::vec2((io.MousePos.x-pos.x)/side-.5f,(io.MousePos.y-pos.y)/side-.5f)*span;
                        ImGui::SetTooltip("%.1f km E / %.1f km S | %.0f m MSL\nScroll to zoom, drag to pan",world.x*.001f,world.y*.001f,terrain.sample(world.x,world.y).height);
                    }
                    const float limit=(terrain.extent()-terrain.extent()/mapZoom_)*.5f;
                    mapCentre_=glm::clamp(mapCentre_,glm::vec2(-limit),glm::vec2(limit));
                    const float span=terrain.extent()/mapZoom_;
                    const auto uv0=(mapCentre_-glm::vec2(span*.5f))/terrain.extent()+glm::vec2(.5f);
                    const auto uv1=(mapCentre_+glm::vec2(span*.5f))/terrain.extent()+glm::vec2(.5f);
                    auto* draw=ImGui::GetWindowDrawList();draw->PushClipRect(pos,end,true);
                    draw->AddImage(static_cast<ImTextureID>(mapMode_==0?mapTexture_:mapMode_==1?chartTexture_:nightTexture_),pos,end,{uv0.x,uv0.y},{uv1.x,uv1.y});
                    auto map=[&](float x,float z){return ImVec2(pos.x+((x-mapCentre_.x)/span+.5f)*side,pos.y+((z-mapCentre_.y)/span+.5f)*side);};
                    for(float grid=-75000;grid<=75000;grid+=25000){
                        const auto a=map(grid,-terrain.extent()*.5f),b=map(grid,terrain.extent()*.5f),c=map(-terrain.extent()*.5f,grid),d=map(terrain.extent()*.5f,grid);
                        draw->AddLine(a,b,IM_COL32(200,225,230,25));draw->AddLine(c,d,IM_COL32(200,225,230,25));
                    }
                    const auto highway=regionHighway();for(std::size_t i=1;i<highway.size();++i)draw->AddLine(map(highway[i-1].x,highway[i-1].y),map(highway[i].x,highway[i].y),IM_COL32(225,201,138,210),1.2f);
                    for(std::size_t t=0;t<regionTowns().size();++t){const auto town=regionTowns()[t];const auto radius=settlementRadius(t);draw->AddRectFilled(map(town.x-radius,town.y-radius),map(town.x+radius,town.y+radius),settlementKind(t)==SettlementKind::City?IM_COL32(190,170,140,180):IM_COL32(161,170,117,140));}
                    const auto from=regionAirports()[state.departureAirport].centre,to=regionAirports()[state.destinationAirport].centre;
                    draw->AddLine(map(from.x,from.y),map(to.x,to.y),IM_COL32(101,227,202,220),2);
                    const glm::dvec2 final(to.x,to.y+regionAirports()[state.destinationAirport].halfLength+2500);
                    draw->AddLine(map(state.worldPosition.x,state.worldPosition.z),map(final.x,final.y),IM_COL32(244,193,81,230),1.8f);
                    draw->AddLine(map(final.x,final.y),map(to.x,to.y),IM_COL32(244,193,81,230),2.2f);
                    for(const auto& airport:regionAirports()){
                        const auto p=map(airport.centre.x,airport.centre.y);
                        draw->AddCircleFilled(p,3,IM_COL32(109,229,222,255));
                        draw->AddLine(map(airport.centre.x,airport.centre.y-airport.halfLength),map(airport.centre.x,airport.centre.y+airport.halfLength),IM_COL32_WHITE,2);
                        const float labelY=airport.code==std::string("AVC")||airport.code==std::string("AVD")?4.f:-15.f;
                        draw->AddText({p.x+5,p.y+labelY},IM_COL32(235,246,249,255),airport.code);
                    }
                    const auto p=map(state.worldPosition.x,state.worldPosition.z);
                    auto direction=state.worldDirection;
                    direction=glm::length(direction)>.001f?glm::normalize(direction):glm::vec2(0,-1);
                    const glm::vec2 right(-direction.y,direction.x);
                    draw->AddCircleFilled(p,6,IM_COL32(10,20,30,240));
                    draw->AddTriangleFilled({p.x+direction.x*7,p.y+direction.y*7},{p.x-direction.x*4+right.x*4,p.y-direction.y*4+right.y*4},{p.x-direction.x*4-right.x*4,p.y-direction.y*4-right.y*4},IM_COL32(255,218,105,255));
                    draw->AddText({pos.x+9,pos.y+8},IM_COL32_WHITE,"N ^");
                    draw->AddLine({pos.x+12,end.y-12},{pos.x+62,end.y-12},IM_COL32_WHITE,2);
                    char scale[48];snprintf(scale,sizeof(scale),"%.1f km",span/side*50*.001f);draw->AddText({pos.x+12,end.y-29},IM_COL32_WHITE,scale);
                    draw->PopClipRect();draw->AddRect(pos,end,IM_COL32(95,133,146,255),3);
                    if(ImGui::SmallButton("Full region")){mapFollow_=false;mapZoom_=1;mapCentre_={0,0};}ImGui::SameLine();
                    if(ImGui::SmallButton("Follow")){mapFollow_=true;mapZoom_=8;mapCentre_={state.worldPosition.x,state.worldPosition.z};}
                    if(ImGui::BeginCombo("Airport",regionAirports()[airportSelection_].name)){
                        for(std::size_t i=0;i<regionAirports().size();++i)if(ImGui::Selectable(regionAirports()[i].name,airportSelection_==static_cast<int>(i)))airportSelection_=static_cast<int>(i);
                        ImGui::EndCombo();
                    }
                    if(ImGui::SmallButton("Inspect airport")){state.flightMode=false;state.worldView=8+airportSelection_;}
                    ImGui::SameLine();
                    if(ImGui::SmallButton("Start here")){state.departureAirport=airportSelection_;state.flightMode=true;state.spawnRequest=7;state.demoCircuit=false;state.paused=false;}
                }
                if(state.onFoot)ImGui::TextWrapped("W/A/S/D walk. Shift runs. Hold right mouse to look. Q/E also turn.");
                else ImGui::TextWrapped("Tab engine. W/S throttle. Q/E steering. H brakes. P parking brake.");
                ImGui::Separator();
                ImGui::TextWrapped("%s",state.interaction.c_str());
                if(ImGui::Button(state.onFoot?"Board aircraft (Enter)":"Exit aircraft (Enter)"))state.interactRequested=true;
                if(!state.playerMessage.empty())ImGui::TextWrapped("%s",state.playerMessage.c_str());
                ImGui::Text("Gates passed: %zu / %zu",state.gateNext,state.gateCount);
                if(state.gateNext<state.gateCount)ImGui::Text("Next gate: %.0f m",state.gateDistance);
                ImGui::Checkbox("HUD",&state.showHud);
                ImGui::Checkbox("Checkpoint markers",&state.showGates);
                ImGui::Checkbox("Pause",&state.paused);
                if(ImGui::Button("Restart hangar session")){
                    state.flightMode=true;state.demoCircuit=false;state.spawnRequest=7;state.paused=false;
                }
                if(ImGui::Button("Runway practice")){
                    state.flightMode=true;state.demoCircuit=false;state.spawnRequest=5;state.paused=false;
                }
                ImGui::TextWrapped("Exit requires a stopped aircraft, gear down, idle throttle, engine off and parking brake set.");
                ImGui::EndTabItem();
            }
            if(ImGui::BeginTabItem("Flight")){
                ImGui::BeginDisabled(state.onFoot);
                if(state.ground.tailContact)ImGui::TextColored({1,.7f,.2f,1},"TAIL SKID CONTACT");
                ImGui::Checkbox("Flight dynamics",&state.flightMode);ImGui::SameLine();ImGui::Checkbox("Pause",&state.paused);
                if(ImGui::Button("Runway")){state.demoCircuit=false;state.flightMode=true;state.spawnRequest=5;state.paused=false;}
                ImGui::SameLine();if(ImGui::Button("Approach")){state.demoCircuit=false;state.flightMode=true;state.spawnRequest=6;state.paused=false;}
                ImGui::SameLine();if(ImGui::Button("Cruise")){state.demoCircuit=false;state.flightMode=true;state.spawnRequest=1;state.paused=false;}
                if(ImGui::Button("Glide")){state.demoCircuit=false;state.flightMode=true;state.spawnRequest=2;state.paused=false;}
                ImGui::SameLine();if(ImGui::Button("Stall (pause)")){state.demoCircuit=false;state.flightMode=true;state.spawnRequest=3;state.paused=true;}
                ImGui::SameLine();if(ImGui::Button("Bank")){state.demoCircuit=false;state.flightMode=true;state.spawnRequest=4;state.paused=false;}
                if(state.flightMode){
                    const auto& t=state.flight;
                    ImGui::TextColored({.3f,.9f,.65f,1},"%s | %d wheel contacts",state.ground.crashed?"CRASHED":state.ground.onGround?"ON GROUND":"AIRBORNE",state.ground.contacts);
                    ImGui::Checkbox("Circuit demo (F6)",&state.demoCircuit);
                    if(state.demoCircuit)ImGui::TextWrapped("Pilot: %s",state.pilotPhase.c_str());
                    ImGui::Text("TAS %.1f m/s (%.1f kt)",t.tas,t.tas*1.94384449);
                    ImGui::Text("EAS %.1f m/s | GS %.1f m/s",t.eas,t.groundSpeed);
                    ImGui::Text("ALT %.1f m MSL | AGL %.1f m",t.altitudeMSL,state.agl);
                    ImGui::Text("VSI %+.2f m/s | %.2f g",t.verticalSpeed,t.normalG);
                    ImGui::Text("HDG %03.0f | Pitch %+.1f | Bank %+.1f",std::fmod(std::round(t.headingDeg),360.),t.pitchDeg,t.bankDeg);
                    ImGui::TextColored(t.stallWarning&&!state.ground.onGround?ImVec4(1,.4f,.15f,1):ImVec4(.3f,.9f,.65f,1),"AoA %+.1f deg | Slip %+.1f deg",t.tas>2?t.alphaDeg:0.,t.tas>2?t.betaDeg:0.);
                    if(t.stalled&&!state.ground.onGround)ImGui::TextColored({1,.35f,.15f,1},"STALL: reduce angle of attack");
                    ImGui::SliderFloat("Throttle",&state.throttle,0,1,"%.2f");
                    if(ImGui::Button("Throttle - (S)"))state.throttle=std::max(0.f,state.throttle-.05f);
                    ImGui::SameLine();if(ImGui::Button("+ (W)"))state.throttle=std::min(1.f,state.throttle+.05f);
                    ImGui::Checkbox("Parking brake (P)",&state.parkingBrake);
                    ImGui::Button("Hold wheel brakes (H)");state.brakesHeld=state.brakesHeld||ImGui::IsItemActive();
                    ImGui::SliderFloat("Pitch trim",&state.trim,-.5f,.5f,"%+.3f");
                    ImGui::Checkbox("Engine",&state.engineOn);ImGui::SameLine();if(ImGui::Button("Spawn trim"))state.trim=state.spawnTrim;
                    ImGui::Checkbox("Gear up",&aircraft.gearUp);ImGui::SliderInt("Flap detent",&aircraft.flapDetent,0,2);
                    ImGui::DragFloat3("Base wind m/s",&state.weather.wind.x,.1f,-50,50,"%.1f",ImGuiSliderFlags_AlwaysClamp);
                    ImGui::TextWrapped("W up / S down: throttle. Q/E: rudder & steering. Hold H: brakes. P: parking brake. Arrows: pitch/roll. G/F: gear/flaps. R: reset.");
                    if(state.ground.onGround)ImGui::TextWrapped("Gear retraction inhibited: weight on wheels.");
                    if(ImGui::CollapsingHeader("Forces and definitions")){
                        ImGui::Text("Lift %.0f N | Drag %.0f N",t.liftN,t.dragN);ImGui::Text("Thrust %.0f N | CL %.3f CD %.3f",t.thrustN,t.cl,t.cd);
                        ImGui::Text("Dynamic q %.0f Pa | rho %.3f",t.dynamicPressure,t.density);
                        ImGui::Text("Ground %.0f N | steer %.1f deg",state.ground.normalForce,state.systems.steeringDeg);
                        ImGui::Text("Takeoffs %d | Landings %d",state.ground.takeoffs,state.ground.landings);
                        ImGui::Text("1g stall reference %.1f m/s",t.stallSpeed);
                        ImGui::Text("Rates P/R/Y: %.1f %.1f %.1f deg/s",t.bodyRatesDeg.x,t.bodyRatesDeg.y,t.bodyRatesDeg.z);
                        ImGui::TextWrapped("TAS is speed relative to the air. EAS is density-corrected equivalent airspeed, not a calibrated pitot instrument. GS is horizontal ground speed. Wind is an air-mass velocity vector (+X east, +Y up, -Z north), not a wind-from bearing.");
                    }
                }else ImGui::TextWrapped("Pose lab preserves Stage 2/3 demonstrations. M returns to a fresh runway start.");
                if(!state.stoppedReason.empty())ImGui::TextWrapped("%s",state.stoppedReason.c_str());
                ImGui::EndDisabled();
                ImGui::EndTabItem();
            }
            if(ImGui::BeginTabItem("View")){
                int mode=static_cast<int>(camera.mode());
                if(ImGui::Combo("Camera",&mode,"Cockpit\0Chase\0Orbit\0Forward HUD\0Wing window seat\0"))camera.setMode(static_cast<CameraMode>(mode));
                ImGui::TextWrapped("Keys: %s / %s / %s / %s",controls.label("camera_cockpit").c_str(),controls.label("camera_chase").c_str(),controls.label("camera_orbit").c_str(),controls.label("camera_hud").c_str());
                ImGui::TextWrapped("Wing window seat: %s",controls.label("camera_window").c_str());
                if(camera.mode()==CameraMode::Orbit){ImGui::SliderFloat("Orbit",&camera.orbitYaw,-180,180,"%.0f deg");ImGui::SliderFloat("Elevation",&camera.orbitPitch,5,80,"%.0f deg");ImGui::SliderFloat("Distance",&camera.orbitDistance,6,1800,"%.1f m");}
                else if(camera.mode()==CameraMode::Chase){ImGui::SliderFloat("Chase orbit",&camera.chaseYaw,-120,120,"%.0f deg");ImGui::SliderFloat("Elevation",&camera.chasePitch,5,65,"%.0f deg");ImGui::SliderFloat("Distance",&camera.chaseDistance,6,45,"%.1f m");}
                else{ImGui::SliderFloat("Look yaw",&camera.lookYaw,-110,110,"%.0f deg");ImGui::SliderFloat("Look pitch",&camera.lookPitch,-55,65,"%.0f deg");}
                if(ImGui::Button("Reset view"))camera.resetView();
                ImGui::SameLine();if(ImGui::Button("Capture"))state.captureRequested=true;
                ImGui::Checkbox("Axes / selected pivot",&state.axes);ImGui::SameLine();ImGui::Checkbox("Wireframe",&state.wireframe);
                ImGui::Checkbox("Pause",&state.paused);ImGui::SameLine();ImGui::Checkbox("VSync",&state.vsync);
                if(ImGui::CollapsingHeader("Pose & part animation",ImGuiTreeNodeFlags_DefaultOpen)){
                    ImGui::BeginDisabled(state.flightMode);
                    auto pose=aircraft.pose();bool changed=ImGui::DragFloat3("Position",&pose.position.x,.10f);
                    auto euler=glm::degrees(glm::eulerAngles(pose.rotation));
                    if(ImGui::SliderFloat3("XYZ angles",&euler.x,-179,179,"%.0f")){pose.rotation=glm::quat(glm::radians(euler));changed=true;}
                    float scale=pose.scale.x;if(ImGui::SliderFloat("Scale",&scale,.5f,1.8f,"%.2f")){pose.scale=glm::vec3(scale);changed=true;}
                    if(changed){pose.position.y=std::clamp(pose.position.y,1.12f,3000.f);aircraft.setPose(pose);}
                    ImGui::Checkbox("World-axis rotation",&aircraft.worldSpaceRotation);
                    if(ImGui::Button("Lift for rotation demo")){auto p=aircraft.pose();p.position.y=8;aircraft.setPose(p);}
                    ImGui::SameLine();if(ImGui::Button("Reset pose"))aircraft.reset();
                    ImGui::EndDisabled();
                    if(state.flightMode)ImGui::Checkbox("Engine",&state.engineOn);else ImGui::Checkbox("Spin propeller",&aircraft.propellerRunning);ImGui::SameLine();ImGui::Checkbox("Gear up",&aircraft.gearUp);
                    ImGui::SliderInt("Flap detent",&aircraft.flapDetent,0,2);
                    ImGui::TextWrapped(state.flightMode?"Flight mode uses forces and moments. Pose/scale edits are disabled; use M for the pose lab.":"Pose lab: arrows/Q/E rotate, PgUp/PgDn change height. M starts airborne physics.");
                }
                ImGui::EndTabItem();
            }
            if(ImGui::BeginTabItem("World")){
                ImGui::Text("Quality: %s",state.quality.c_str());
                ImGui::Combo("Sun shadows (F8)", &state.shadowQuality, "Off\0Low (512)\0High (1024)\0");
                ImGui::SliderFloat("Receiver bias", &state.shadowBias, 0.f, 3.f, "%.2f x");
                ImGui::Checkbox("Sun depth map (F9)", &state.shadowDebug);
                if (state.shadowDebug && (!state.shadowQuality || time.evaluate().sunStrength <= .001f))
                    ImGui::TextWrapped("Select Low or High shadows and daylight to inspect the depth map.");
                ImGui::Checkbox("Adaptive scene quality",&state.automaticQuality);
                if(ImGui::SliderFloat("Scene scale",&state.renderScale,.5f,1.f,"%.2f"))state.automaticQuality=false;
                const char* aaNames[]={"Off","2x MSAA","4x MSAA","8x MSAA"};int aa=state.msaa==8?3:state.msaa==4?2:state.msaa==2?1:0;
                if(ImGui::Combo("Geometry antialiasing",&aa,aaNames,4))state.msaa=aa==3?8:aa==2?4:aa==1?2:0;
                ImGui::Checkbox("FXAA edge smoothing",&state.fxaa);
                ImGui::TextDisabled("Active MSAA: %dx",state.actualMSAA);
                ImGui::Text("Scene %dx%d; UI stays native",m.sceneWidth,m.sceneHeight);
                float hour=static_cast<float>(time.hour());if(ImGui::SliderFloat("24h time",&hour,0,23.999f,"%.2f h"))time.setHour(hour);
                int h=static_cast<int>(time.hour()),m=static_cast<int>(std::floor(time.hour()*60.+1e-6))%60;
                if(ImGui::InputInt("Hour",&h))time.setHour(std::clamp(h,0,23)+m/60.);
                if(ImGui::InputInt("Minute",&m))time.setHour(h+std::clamp(m,0,59)/60.);
                ImGui::Text("Clock: %s",time.label().c_str());
                if(ImGui::Button("Dawn"))time.setHour(5.7);
                ImGui::SameLine();if(ImGui::Button("Morning"))time.setHour(8);
                if(ImGui::Button("Noon"))time.setHour(12);
                ImGui::SameLine();if(ImGui::Button("Afternoon"))time.setHour(15);
                if(ImGui::Button("Evening"))time.setHour(17.5);
                ImGui::SameLine();if(ImGui::Button("Dusk"))time.setHour(18.2);
                ImGui::SameLine();if(ImGui::Button("Night"))time.setHour(22);
                ImGui::Checkbox("Cycle day/night",&time.cycling);float rate=static_cast<float>(time.rate);if(ImGui::SliderFloat("Clock speed",&rate,0,3600,"%.0f x"))time.rate=rate;
                ImGui::SliderFloat("Sun strength",&time.sunStrength,0,4,"%.2f");ImGui::SliderFloat("Exposure",&time.exposureBias,.3f,3,"%.2f");
                ImGui::Checkbox("Textures",&state.textures);ImGui::SameLine();ImGui::Checkbox("Lighting",&state.lighting);ImGui::Checkbox("Normal view",&state.normals);ImGui::SameLine();ImGui::Checkbox("Aircraft lights",&state.aircraftLights);
                ImGui::Separator();ImGui::Text("Scenery inspection viewpoints");
                ImGui::BeginDisabled(state.flightMode);
                if(ImGui::Button("Airport"))state.worldView=1;
                ImGui::SameLine();if(ImGui::Button("Coast"))state.worldView=2;
                ImGui::SameLine();if(ImGui::Button("Ridge"))state.worldView=3;
                ImGui::SameLine();if(ImGui::Button("Overview"))state.worldView=4;
                if(terrain.expanded()){
                    if(ImGui::Button("Archipelago"))state.worldView=5;
                    ImGui::SameLine();if(ImGui::Button("Bridges"))state.worldView=6;
                    ImGui::SameLine();if(ImGui::Button("Lake"))state.worldView=7;
                    if(ImGui::Button("Grass meadow"))state.worldView=16;
                if(ImGui::Button("Biome forest")){state.flightMode=false;state.worldView=17;}ImGui::SameLine();if(ImGui::Button("Village")){state.flightMode=false;state.worldView=18;}
                }
                ImGui::EndDisabled();
                if(state.flightMode)ImGui::TextWrapped("Scenery teleport buttons are available in the pose lab (M).");
                ImGui::Checkbox("Surface query marker",&state.surfaceMarker);
                const auto p=aircraft.pose().position;const auto sample=terrain.sample(p.x,p.z);
                ImGui::Text("Terrain here: %.3f m",sample.height);ImGui::Text("Sea level: %.1f m",Terrain::seaLevel);
                ImGui::Text("Inside world: %s",sample.inside?"yes":"no (query clamps)");
                ImGui::TextWrapped("Terrain queries use the exact rendered triangle, not a separate smooth height equation. Viewpoint buttons reposition the pose preview; they are not flight.");
                ImGui::EndTabItem();
            }
            if(ImGui::BeginTabItem("Weather")){
                ImGui::PushItemWidth(160);
                if(ImGui::Combo("Preset",&state.weatherPreset,"Calm\0Breezy\0Rain\0")){
                    const auto seed=state.weather.seed;
                    const char* presets[]={"calm","breezy","rain"};
                    state.weather=WeatherSettings::preset(presets[state.weatherPreset]);state.weather.seed=seed;
                    time.hazeDensity=state.weatherPreset==2?.0012f:.00018f;
                    time.fogFalloff=state.weatherPreset==2?.008f:.006f;
                    state.resetWeather=true;
                }
                int seed=static_cast<int>(state.weather.seed);
                if(ImGui::InputInt("Weather seed",&seed))state.weather.seed=static_cast<std::uint32_t>(std::max(0,seed));
                if(ImGui::Button("Restart weather sequence"))state.resetWeather=true;
                ImGui::SliderFloat3("Base wind (m/s)",&state.weather.wind.x,-20,20,"%.1f");
                ImGui::SliderFloat("Gusts (m/s)",&state.weather.gusts,0,10,"%.1f");
                ImGui::SliderFloat("Turbulence",&state.weather.turbulence,0,2,"%.2f");
                ImGui::Text("Actual wind %.1f, %.1f, %.1f",state.actualWind.x,state.actualWind.y,state.actualWind.z);
                ImGui::SliderFloat("Cloud cover",&state.weather.clouds,0,1,"%.2f");
                ImGui::SliderFloat("Rain",&state.weather.rain,0,1,"%.2f");
                ImGui::Text("Rain streaks visible: %d",state.rainVisible);
                ImGui::Checkbox("Aircraft lights (L)",&state.aircraftLights);
                ImGui::Checkbox("Strobes",&state.strobes);
                ImGui::Checkbox("Runway lights",&state.runwayLights);
                ImGui::Checkbox("Frustum culling",&state.culling);
                ImGui::Text("Terrain grid: %d x %d",state.terrainCells,state.terrainCells);
                ImGui::TextWrapped("Terrain detail is selected at startup with --terrain-detail low, medium or high. Collision queries use that same mesh.");
                ImGui::PopItemWidth();
                ImGui::EndTabItem();
            }
            if(ImGui::BeginTabItem("Effects")){
                ImGui::Checkbox("Smoke emission (F10)",&state.smoke.enabled);
                ImGui::Checkbox("Airshow trail",&state.smoke.trail);
                ImGui::SliderFloat("Particles / second",&state.smoke.rate,0,120,"%.0f");
                ImGui::SliderFloat("Smoke lifetime",&state.smoke.lifetime,1,10,"%.1f s");
                ImGui::Text("Pool %zu / %zu",state.smokeAlive,state.smokeCapacity);
                if(state.smokeDropped)ImGui::Text("Pool full: %llu skipped",static_cast<unsigned long long>(state.smokeDropped));
                if(ImGui::Button("Clear smoke"))state.clearSmoke=true;
                ImGui::TextWrapped("Base wind, gusts and rain are in Weather.");
                ImGui::TextWrapped("Smoke follows the engine and wind. F10 stops new particles while the existing plume fades.");
                ImGui::Separator();
                ImGui::Checkbox("Fog (F11)",&time.fogEnabled);
                ImGui::SliderFloat("Fog density",&time.hazeDensity,0,.03f,"%.5f",ImGuiSliderFlags_Logarithmic);
                ImGui::SliderFloat("Height falloff",&time.fogFalloff,0,.05f,"%.3f");
                ImGui::SliderFloat("Fog base height",&time.fogBase,-50,500,"%.0f m");
                if(ImGui::Button("Light haze")){time.fogEnabled=true;time.hazeDensity=.00018f;time.fogFalloff=.006f;}
                if(ImGui::Button("Morning mist")){time.fogEnabled=true;time.hazeDensity=.003f;time.fogFalloff=.015f;}
                if(ImGui::Button("Uniform fog")){time.fogEnabled=true;time.hazeDensity=.002f;time.fogFalloff=0;}
                ImGui::TextWrapped("Fog colour follows the day/night horizon. Zero falloff gives uniform fog. Time controls are in World.");
                ImGui::EndTabItem();
            }
            if(ImGui::BeginTabItem("Models")){
                ImGui::Checkbox("Imported aircraft (F7)",&state.importedModel);
                ImGui::TextWrapped("%s",state.modelStatus.empty()?"Procedural selected; F7 loads the bundled aircraft.":state.modelStatus.c_str());
                if(state.modelAsset){const auto& asset=*state.modelAsset;const auto size=asset.maximum-asset.minimum;
                    ImGui::Text("%zu triangles | %zu nodes",asset.triangles,asset.nodes.size());
                    ImGui::Text("%zu primitives | %zu materials",asset.primitives.size(),asset.materials.size());
                    ImGui::Text("Bounds %.2f x %.2f x %.2f m",size.x,size.y,size.z);
                    ImGui::Text("CPU loads %zu | GPU uploads %zu",state.modelCpuLoads,state.modelUploads);
                    ImGui::Text("GPU colour textures: %zu",state.modelTextures);
                    ImGui::Checkbox("Animate model parts",&state.modelAnimate);ImGui::Checkbox("Selected node pivot axes",&state.modelAxes);
                    if(!asset.animations.empty())ImGui::SliderInt("Authored clip",&state.modelClip,-1,static_cast<int>(asset.animations.size())-1);
                    ImGui::TextWrapped("-1 uses mapped aircraft controls; clips use world animation seconds. Cockpit view keeps the procedural panel.");
                    ImGui::TextWrapped("Bundled C172: e737, CC BY 4.0; prior optimisation God's Eye View. Adapted rig/PNG assets; see assets/models/c172/ATTRIBUTION.md.");
                    ImGui::BeginDisabled(state.flightMode);ImGui::SliderFloat("Visual scale",&state.modelScale,.1f,5.f,"%.2f");ImGui::SliderFloat("Visual yaw",&state.modelYaw,-180,180,"%.0f");ImGui::DragFloat3("Visual offset",&state.modelOffset.x,.01f);ImGui::EndDisabled();
                    ImGui::TextWrapped("Visual placement never changes physics/collision proxies. Calibration edits are enabled in pose lab (M).");
                    ImGui::Separator();for(int node:asset.roots)importedTree(asset,node,state.modelNode);
                    if(state.modelNode>=0&&state.modelNode<static_cast<int>(asset.nodes.size())){const auto& n=asset.nodes[state.modelNode];ImGui::Text("Local pivot %.2f %.2f %.2f",n.local[3].x,n.local[3].y,n.local[3].z);}
                }
                ImGui::EndTabItem();
            }
            if(ImGui::BeginTabItem("Parts")){
                const auto& scene=aircraft.scene();const auto& n=scene.node(aircraft.selectedNode);
                ImGui::TextWrapped("Select a node to see its pivot axes.");ImGui::TextWrapped("Selected: %s",n.name.c_str());
                ImGui::Text("Local: %.2f, %.2f, %.2f",n.local.position.x,n.local.position.y,n.local.position.z);
                auto w=scene.worldPosition(aircraft.selectedNode);ImGui::Text("World: %.2f, %.2f, %.2f",w.x,w.y,w.z);
                ImGui::Checkbox("Show axes",&state.axes);ImGui::Separator();tree(scene,aircraft.root(),aircraft.selectedNode);ImGui::EndTabItem();
            }
            if(ImGui::BeginTabItem("Controls")){
                ImGui::TextWrapped("Edit config/controls.ini, rebuild, then reload. With --controls PATH you can reload that file directly.");
                if(ImGui::Button("Reload controls"))state.reloadRequested=true;
                ImGui::TextWrapped("%s",controlsStatus.c_str());
                ImGui::TextWrapped("Reload key: %s",controls.label("reload_controls").c_str());ImGui::Separator();
                for(const auto& [name,binding]:controls.bindings()){(void)binding;ImGui::Text("%s",name.c_str());ImGui::SameLine(182);ImGui::TextColored({.2f,.83f,.75f,1},"%s",controls.label(name).c_str());}
                ImGui::EndTabItem();
            }
            if(ImGui::BeginTabItem("Stats")){
                ImGui::Text("Quality: %s / scale %.2f",state.quality.c_str(),state.renderScale);
                ImGui::Text("Scene: %dx%d",m.sceneWidth,m.sceneHeight);
                ImGui::Text("Terrain chunks: %d / %d",m.visibleChunks,m.totalChunks);
                ImGui::TextDisabled("FPS uses measured wall time");
                ImGui::Text("%.1f FPS | %.2f ms",m.fps,m.frameMs);ImGui::Text("P95 %.1f | P99 %.1f | max %.1f ms",m.p95Ms,m.p99Ms,m.maxMs);ImGui::Text("Frames > 50 ms: %llu",static_cast<unsigned long long>(m.hitches));if(m.gpuMs>=0)ImGui::Text("GPU %.2f ms (delayed sample)",m.gpuMs);ImGui::Text("Fixed %.0f Hz | %d ticks/frame",m.fixedHz,m.steps);
                ImGui::Text("Ticks %llu | alpha %.2f",m.ticks,m.alpha);ImGui::Text("Draws %d | triangles %d",m.drawCalls,m.triangles);
                ImGui::Text("Catch-up dropped %.3f s",m.dropped);ImGui::Text("Scene nodes %d",static_cast<int>(aircraft.scene().size()));
                const auto p=aircraft.pose().rotation;ImGui::Text("Q (wxyz): %.3f %.3f %.3f %.3f",p.w,p.x,p.y,p.z);
                ImGui::Separator();ImGui::TextWrapped("%s",driver.c_str());ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
        ImGui::End();
    }
    if(state.showHud&&!state.onFoot&&(camera.mode()==CameraMode::Hud || camera.mode()==CameraMode::Cockpit)){
        const auto colour=IM_COL32(127,255,190,230);auto* draw=ImGui::GetForegroundDrawList();const ImVec2 centre{size.x*.5f,size.y*.5f};
        draw->AddLine({centre.x-13,centre.y},{centre.x-4,centre.y},colour,1.5f);draw->AddLine({centre.x+4,centre.y},{centre.x+13,centre.y},colour,1.5f);
        draw->AddLine({centre.x,centre.y-4},{centre.x,centre.y+7},colour,1.5f);
        if(!state.flightMode){
            char text[128];snprintf(text,sizeof(text),"POSE LAB | WORLD Y %.1f m",aircraft.renderedPose().position.y);
            draw->AddText({size.x*.5f-130,66},colour,text);
        }
    }
    if(state.showHud&&state.flightMode&&!state.onFoot&&!state.ground.crashed){
        const auto& t=state.flight;const float x=state.showPanel&&size.x>700?355.f:20.f,y=66.f;
        const auto colour=t.stallWarning&&!state.ground.onGround?IM_COL32(255,150,70,255):IM_COL32(140,255,195,255);
        auto* draw=ImGui::GetForegroundDrawList();char line[256];
        snprintf(line,sizeof(line),"TAS %.1f kt | GS %.1f kt | ALT %.0f m MSL | VSI %+.1f m/s",t.tas*1.94384449,t.groundSpeed*1.94384449,t.altitudeMSL,t.verticalSpeed);
        draw->AddText({x,y},colour,line);
        snprintf(line,sizeof(line),"AoA %+.1f | BANK %+.1f | HDG %03.0f | %.2f g | THR %.0f%% | %s",t.tas>2?t.alphaDeg:0.,t.bankDeg,std::fmod(std::round(t.headingDeg),360.),t.normalG,t.throttle*100,t.engineOn?"ENGINE ON":"ENGINE OFF");
        draw->AddText({x,y+20},colour,line);
        if(state.expanded){snprintf(line,sizeof(line),"AVH HIGHLAND | %.1f km | BRG %03.0f | %s",state.routeDistance*.001,state.routeHeading,state.tripComplete?"ARRIVED / PARKED":"RUNWAY ELEV 103 m MSL");draw->AddText({x,y+40},IM_COL32(160,225,245,255),line);}
        if(t.stalled&&!state.ground.onGround)draw->AddText({x,y+60},IM_COL32(255,100,70,255),"STALL - LOWER ANGLE OF ATTACK, THEN RECOVER AIRSPEED");
        if(!state.stoppedReason.empty())draw->AddText({x,y+60},IM_COL32(255,160,80,255),state.stoppedReason.c_str());
    }

    if(state.showHud){
        auto* draw=ImGui::GetForegroundDrawList();
        const float x=state.showPanel&&size.x>700?355.f:20.f;
        if(state.onFoot){
            draw->AddText({x,68},IM_COL32(190,235,230,255),state.objective.c_str());
            draw->AddText({x,size.y-90},IM_COL32(230,240,240,255),state.interaction.c_str());
        }else if(state.ground.crashed){
            draw->AddText({x,68},IM_COL32(255,170,100,255),state.stoppedReason.c_str());
            draw->AddText({x,90},IM_COL32(220,225,230,255),"Crash aftermath | Right mouse: orbit | Scroll: zoom | R: reset");
        }else if(state.flightMode&&state.gateNext<state.gateCount){
            char text[160];
            snprintf(text,sizeof(text),"GATE %zu / %zu | %.0f m | HDG %03.0f | ALT %.0f m",state.gateNext+1,state.gateCount,state.gateDistance,state.gateHeading,state.gateAltitude);
            draw->AddText({x,130},IM_COL32(110,235,215,255),text);
        }
    }

    ImGui::SetNextWindowPos({0,size.y-42});ImGui::SetNextWindowSize({size.x,42});ImGui::Begin("Status",nullptr,fixed|ImGuiWindowFlags_NoScrollbar);
    ImGui::Text("%s | %s",state.onFoot?"On foot":cameraName(camera.mode()),state.ground.crashed?(state.paused?"CRASHED / PAUSED | R reset":"CRASHED | R reset"):state.paused?"PAUSED":state.onFoot?"W/A/S/D walk | Right mouse look | Enter board":state.flightMode?(state.ground.onGround?"GROUND | W/S throttle | H brakes | P parking":"AIRBORNE | W/S throttle | R reset"):"POSE LAB | M flight");ImGui::End();
}
void BootstrapPanel::render() { ImGui::Render();ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData()); }
}
