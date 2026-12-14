#pragma once
#include <array>
#include <glm/glm.hpp>
#include <string>
#include <vector>
namespace av {
// All positions and dimensions are metres. Fictional airports in one continuous region.
struct AirportDefinition {
    const char* code; const char* name;
    glm::dvec2 centre;
    double elevation, halfWidth, halfLength;
};
inline const std::array<AirportDefinition,6>& regionAirports() {
    static const std::array<AirportDefinition,6> a={{{"AVC","Coast International",{0,0},0,30,1400},
        {"AVH","Highland Regional",{10000,-7000},95,22.5,1250},
        {"AVT","Sky Mesa Tabletop",{-21000,-7000},1420,22.5,1150},
        {"AVS","Coral Shore Island",{40500,12200},16,21,1200},
        {"AVD","Dune Oasis",{53000,22500},145,27.5,1450},
        {"AVI","Frostfjord Alpine",{-58000,-45000},680,24,1300}}};
    return a;
}
struct RegionBox {glm::dvec3 centre,half;bool light=false;};
std::vector<RegionBox> transportHangar(const AirportDefinition& airport);
bool regionRunway(const AirportDefinition& airport,double x,double z);
bool regionPavement(const AirportDefinition& airport,double x,double z);
float airportFlatten(float x,float z,float generated);
std::vector<glm::vec2> regionHighway();
inline const std::array<glm::vec2,25>& regionTowns(){
    static const std::array<glm::vec2,25> towns={glm::vec2(1550,450),{3000,-850},{6100,-3200},{9000,-5000},{10500,-4900},{-2500,2800},{-6500,-2000},
        {-19000,-7300},{39100,12600},{54800,22800},{-56300,-44200},{26000,34000},{-38000,22000},
        {5200,4800},{-8200,6200},{11500,4200},{-11500,-9800},{38000,10300},{56000,25500},
        {-60300,-47000},{23500,32800},{9500,55300},{-36500,-33500},{64600,-21400},{-58500,42500}};
    return towns;
}
enum class SettlementKind {City, Town, Village};
inline SettlementKind settlementKind(std::size_t i){return i==0||i==4||i==11||i==23?SettlementKind::City:i==1||i==2||i==8||i==9||i==12||i==20?SettlementKind::Town:SettlementKind::Village;}
inline float settlementRadius(std::size_t i){return settlementKind(i)==SettlementKind::City?1050.f:settlementKind(i)==SettlementKind::Town?560.f:340.f;}
inline float settlementStreet(std::size_t i){return settlementKind(i)==SettlementKind::Village?160.f:140.f;}
struct AirportStyle {glm::vec3 terminalColour,roofColour;float terminalLength,terminalHeight,towerHeight;int gates;bool approachLights;};
AirportStyle airportStyle(std::size_t index);
struct RunwayFixture {glm::vec3 position,half,colour;};
std::vector<RunwayFixture> airportRunwayFixtures(const AirportDefinition& airport,std::size_t index);
// Shared by hangar rendering, physical walls and selectable fleet stands.
glm::vec3 fleetStand(std::size_t slot);
bool hangarExitLane(double x,double z);
std::vector<RegionBox> fleetHangars(const AirportDefinition& airport);
struct IslandDefinition {glm::vec2 centre,radius;float height;};
inline const std::array<IslandDefinition,9>& regionIslands(){
    static const std::array<IslandDefinition,9> islands={{{{38000,12000},{6200,4800},900},
        {{-38000,22000},{5800,4300},650},{{26000,34000},{6500,4800},1200},
        {{53000,22500},{12500,10000},540},{{-59000,-46000},{13500,11000},3700},
        {{9000,56000},{8000,6000},1750},{{-37000,-34000},{7200,5100},1500},
        {{65000,-22000},{8500,6500},950},{{-59000,43000},{9500,7000},1850}}};
    return islands;
}
}
