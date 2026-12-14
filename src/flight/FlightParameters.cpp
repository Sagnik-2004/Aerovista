#include "flight/FlightDynamics.hpp"
#include <fstream>
#include <map>
#include <set>
#include <cmath>
#include <stdexcept>
namespace av {
namespace {
std::string trim(const std::string& s){const auto a=s.find_first_not_of(" \t\r\n"),b=s.find_last_not_of(" \t\r\n");return a==std::string::npos?"":s.substr(a,b-a+1);}
}
void FlightParameters::validate()const{
    auto range=[](double v,double lo,double hi,const char* name){if(!std::isfinite(v)||v<lo||v>hi)throw std::invalid_argument(std::string("Invalid flight parameter: ")+name);};
    for(double v:{bodyScale.x,bodyScale.y,bodyScale.z})range(v,.4,3,"airframe scale");
    range(mass,100,600000,"mass");range(area,1,1000,"area");range(span,2,100,"span");range(chord,.2,20,"chord");
    for(double v:{inertia.x,inertia.y,inertia.z})range(v,10,5e9,"inertia");
    range(gravity,0,20,"gravity");range(density0,0,2,"density0");range(densityHeight,1000,20000,"density height");
    range(cl0,-1,1,"CL0");range(clAlpha,1,8,"CL alpha");range(cd0,.001,1,"CD0");range(efficiency,.1,1,"efficiency");
    range(stallAngle,8,25,"stall angle");range(stallTransition,2,30,"stall transition");range(separatedLift,0,2,"separated lift");
    for(double v:{stallDrag,flapLift,flapDrag,gearDrag,windmillDrag,pitchStability,stallPitch,aileronPower,rollDamping,dihedral,rudderPower,yawStability,yawDamping,adverseYaw,sideForce})range(v,0,4,"aerodynamic derivative");
    range(pitchBias,-1,1,"pitch bias");range(elevatorPower,.01,2,"elevator power");range(pitchDamping,.1,60,"pitch damping");
    range(jetThrust,0,2000000,"jet thrust");range(powerWatts,0,1e7,"power");range(propEfficiency,.1,1,"propeller efficiency");range(staticThrust,1,100000,"static thrust");range(servoSeconds,.02,2,"servo time");
    range(spawnAltitude,100,5000,"spawn altitude");range(spawnSpeed,20,180,"spawn speed");range(spawnHeading,-36000,36000,"heading");
    range(spawnXZ.x,-1800,1800,"spawn x");range(spawnXZ.z,-1800,1800,"spawn z");
    for(double v:{wind.x,wind.y,wind.z})range(v,-100,100,"wind");
    if(glm::length(wind)>150)throw std::invalid_argument("Wind magnitude exceeds 150m/s");
}
FlightParameters FlightParameters::load(const std::filesystem::path& path){
    FlightParameters p;std::ifstream input(path);if(!input)throw std::runtime_error("Cannot read flight settings: "+path.string());
    std::map<std::string,double*> values={
        {"aircraft.mass_kg",&p.mass},{"aircraft.wing_area_m2",&p.area},{"aircraft.span_m",&p.span},{"aircraft.chord_m",&p.chord},
        {"aircraft.inertia_x",&p.inertia.x},{"aircraft.inertia_y",&p.inertia.y},{"aircraft.inertia_z",&p.inertia.z},
        {"aircraft.gravity",&p.gravity},{"aircraft.density_sea_level",&p.density0},{"aircraft.density_height_m",&p.densityHeight},
        {"aero.cl0",&p.cl0},{"aero.cl_alpha",&p.clAlpha},{"aero.cd0",&p.cd0},{"aero.oswald_efficiency",&p.efficiency},
        {"aero.stall_angle_deg",&p.stallAngle},{"aero.stall_transition_deg",&p.stallTransition},{"aero.separated_lift",&p.separatedLift},{"aero.stall_drag",&p.stallDrag},
        {"aero.flap_lift",&p.flapLift},{"aero.flap_drag",&p.flapDrag},{"aero.gear_drag",&p.gearDrag},{"aero.windmill_drag",&p.windmillDrag},{"aero.side_force",&p.sideForce},
        {"moments.pitch_bias",&p.pitchBias},{"moments.pitch_stability",&p.pitchStability},{"moments.elevator_power",&p.elevatorPower},{"moments.pitch_damping",&p.pitchDamping},{"moments.stall_pitch",&p.stallPitch},
        {"moments.aileron_power",&p.aileronPower},{"moments.roll_damping",&p.rollDamping},{"moments.dihedral",&p.dihedral},
        {"moments.rudder_power",&p.rudderPower},{"moments.yaw_stability",&p.yawStability},{"moments.yaw_damping",&p.yawDamping},{"moments.adverse_yaw",&p.adverseYaw},
        {"engine.jet_thrust_n",&p.jetThrust},{"engine.power_watts",&p.powerWatts},{"engine.prop_efficiency",&p.propEfficiency},{"engine.static_thrust_n",&p.staticThrust},{"engine.servo_seconds",&p.servoSeconds},
        {"spawn.altitude_msl_m",&p.spawnAltitude},{"spawn.airspeed_mps",&p.spawnSpeed},{"spawn.heading_deg",&p.spawnHeading},{"spawn.x_m",&p.spawnXZ.x},{"spawn.z_m",&p.spawnXZ.z},
        {"wind.x_mps",&p.wind.x},{"wind.y_mps",&p.wind.y},{"wind.z_mps",&p.wind.z}};
    const std::set<std::string> sections={"aircraft","aero","moments","engine","spawn","wind"};
    std::set<std::string> seen;std::string section,line;int number=0;
    while(std::getline(input,line)){
        ++number;line=trim(line.substr(0,line.find_first_of("#;")));if(line.empty())continue;
        if(line.front()=='['&&line.back()==']'){section=trim(line.substr(1,line.size()-2));if(!sections.count(section))throw std::runtime_error("Unknown flight section: "+section);continue;}
        const auto equal=line.find('=');if(equal==std::string::npos)throw std::runtime_error("Invalid flight.ini line "+std::to_string(number));
        const auto key=section+'.'+trim(line.substr(0,equal)),text=trim(line.substr(equal+1));
        try{
            if(!values.count(key))throw std::invalid_argument("Unknown setting "+key);
            if(!seen.insert(key).second)throw std::invalid_argument("Duplicate setting "+key);
            std::size_t used=0;const double v=std::stod(text,&used);
            if(used!=text.size()||!std::isfinite(v))throw std::invalid_argument("Expected a finite number");
            *values.at(key)=v;
        }catch(const std::exception& e){throw std::runtime_error("Flight settings line "+std::to_string(number)+": "+e.what());}
    }
    p.validate();return p;
}
}
