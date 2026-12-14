#include "flight/FlightRecorder.hpp"
#include <iomanip>
#include <stdexcept>
namespace av {
FlightRecorder::FlightRecorder(const std::filesystem::path& path){
    if(!path.parent_path().empty())std::filesystem::create_directories(path.parent_path());
    file_.open(path);if(!file_)throw std::runtime_error("Cannot open telemetry CSV: "+path.string());
    file_<<"flight_id,time_s,tas_mps,eas_mps,groundspeed_mps,altitude_msl_m,agl_m,surface_valid,vertical_speed_mps,alpha_deg,beta_deg,heading_deg,pitch_deg,bank_deg,normal_g,throttle,trim,engine_on,stalled,lift_n,drag_n,thrust_n,cl,cd,dynamic_pressure_pa,air_density_kgm3,x_m,y_m,z_m,vx_mps,vy_mps,vz_mps,wind_x_mps,wind_y_mps,wind_z_mps,pitch_rate_degps,roll_rate_degps,yaw_rate_degps,q_w,q_x,q_y,q_z,pitch_control,roll_control,yaw_control,flaps_fraction,gear_fraction,on_ground,wheel_contacts,normal_reaction_n,brake,steering_deg,parking_or_brake,crashed,takeoffs,landings,on_runway,wheel_angle_rad\n";
    file_<<std::setprecision(10);
}
void FlightRecorder::write(unsigned id,const FlightState& s,const FlightTelemetry& t,double agl,bool valid,const GroundReport* ground,const AircraftSystems* systems){
    const GroundReport empty;const AircraftSystems absent;const auto& g=ground?*ground:empty;const auto& a=systems?*systems:absent;
    file_<<id<<','<<t.seconds<<','<<t.tas<<','<<t.eas<<','<<t.groundSpeed<<','<<t.altitudeMSL<<',';
    if(valid)file_<<agl;
    file_<<','<<valid<<','<<t.verticalSpeed<<','<<t.alphaDeg<<','<<t.betaDeg<<','<<t.headingDeg<<','<<t.pitchDeg<<','<<t.bankDeg<<','<<t.normalG<<','<<t.throttle<<','<<t.trim<<','<<t.engineOn<<','<<t.stalled<<','<<t.liftN<<','<<t.dragN<<','<<t.thrustN<<','<<t.cl<<','<<t.cd<<','<<t.dynamicPressure<<','<<t.density<<','<<s.position.x<<','<<s.position.y<<','<<s.position.z<<','<<s.velocity.x<<','<<s.velocity.y<<','<<s.velocity.z<<','<<t.wind.x<<','<<t.wind.y<<','<<t.wind.z<<','<<t.bodyRatesDeg.x<<','<<t.bodyRatesDeg.y<<','<<t.bodyRatesDeg.z<<','<<s.orientation.w<<','<<s.orientation.x<<','<<s.orientation.y<<','<<s.orientation.z<<','<<s.surfaces.x<<','<<s.surfaces.y<<','<<s.surfaces.z<<','<<t.flaps<<','<<t.gear<<','<<g.onGround<<','<<g.contacts<<','<<g.normalForce<<','<<g.brake<<','<<a.steeringDeg<<','<<(g.brake>.5)<<','<<g.crashed<<','<<g.takeoffs<<','<<g.landings<<','<<g.onRunway<<','<<a.wheelAngle<<'\n';
    file_.flush();if(!file_)throw std::runtime_error("Telemetry CSV write failed");
}
}
