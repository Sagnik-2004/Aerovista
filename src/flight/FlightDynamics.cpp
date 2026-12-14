#include "flight/FlightDynamics.hpp"
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace av {
namespace {
bool finite(glm::dvec3 v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
double smooth(double a,double b,double v){v=std::clamp((v-a)/(b-a),0.,1.);return v*v*(3-2*v);}
FlightInputs checked(FlightInputs u){
    for(double v:{u.pitch,u.roll,u.yaw,u.throttle,u.trim,u.flaps,u.gear})
        if(!std::isfinite(v))throw std::invalid_argument("Non-finite flight input");
    if(!finite(u.disturbanceMoment))throw std::invalid_argument("Non-finite disturbance moment");
    u.pitch=std::clamp(u.pitch,-1.,1.);u.roll=std::clamp(u.roll,-1.,1.);u.yaw=std::clamp(u.yaw,-1.,1.);
    u.throttle=std::clamp(u.throttle,0.,1.);u.trim=std::clamp(u.trim,-.5,.5);
    u.flaps=std::clamp(u.flaps,0.,1.);u.gear=std::clamp(u.gear,0.,1.);return u;
}
}
FlightDynamics::FlightDynamics(FlightParameters p,double sea):parameters_(p),seaLevel_(sea),wind_(p.wind){
    p.validate();if(!std::isfinite(sea))throw std::invalid_argument("Invalid sea-level datum");spawn();
}
void FlightDynamics::setWind(glm::dvec3 v){
    if(!finite(v)||glm::length(v)>150)throw std::invalid_argument("Wind must be finite and <=150 m/s");
    wind_=v;
}
void FlightDynamics::setState(const FlightState& s){
    const double n=glm::length(s.orientation);
    if(!finite(s.position)||!finite(s.velocity)||!finite(s.angularVelocity)||!finite(s.surfaces)||!std::isfinite(s.seconds)||s.seconds<0||!std::isfinite(n)||n<1e-10)
        throw std::invalid_argument("Invalid rigid-body state");
    state_=s;state_.orientation=glm::normalize(s.orientation);
}
double FlightDynamics::densityAt(double altitude)const{
    return parameters_.density0*std::exp(-std::clamp(altitude,-500.,parameters_.fighter?25000.:15000.)/parameters_.densityHeight);
}
double FlightDynamics::unitThrust(double speed,double density)const{
    const auto& p=parameters_;const double ratio=p.density0>0?density/p.density0:0;
    if(p.transport())return p.jetThrust*std::pow(ratio,.7)*std::max(.55,1-speed*.001);
    return std::min(p.staticThrust,p.powerWatts*p.propEfficiency/std::max(speed,15.))*std::pow(ratio,.7);
}
FlightForces FlightDynamics::forces(const FlightState& s,const FlightInputs& input)const{
    const auto u=checked(input);const auto& p=parameters_;FlightForces f;
    f.airVelocity=s.velocity-wind_;
    const double speed=glm::length(f.airVelocity);
    const auto q=glm::normalize(s.orientation);const auto body=glm::conjugate(q)*f.airVelocity;
    const glm::dvec3 right=q*glm::dvec3(1,0,0),forward=q*glm::dvec3(0,0,-1);
    const auto direction=speed>1e-8?f.airVelocity/speed:forward;
    f.alpha=speed>1e-6?std::atan2(-body.y,-body.z):0;
    f.beta=speed>1e-6?std::asin(std::clamp(body.x/speed,-1.,1.)):0;
    f.density=densityAt(s.position.y-seaLevel_);f.dynamicPressure=.5*f.density*speed*speed;
    const double critical=glm::radians(p.stallAngle),absAlpha=std::abs(f.alpha);
    f.stallBlend=smooth(critical,critical+glm::radians(p.stallTransition),absAlpha);
    const double attached=p.cl0+p.clAlpha*std::clamp(f.alpha,-critical,critical)+p.flapLift*u.flaps;
    const double separated=p.separatedLift*std::sin(2*f.alpha);
    f.cl=glm::mix(attached,separated,f.stallBlend);
    const double aspect=p.span*p.span/p.area,k=1/(glm::pi<double>()*p.efficiency*aspect);
    f.cd=p.cd0+k*f.cl*f.cl+p.flapDrag*u.flaps+p.gearDrag*u.gear;
    if(!u.engineOn)f.cd+=p.windmillDrag;
    f.cd+=p.stallDrag*std::pow(std::sin(f.alpha),2)*f.stallBlend+.15*f.beta*f.beta;
    f.cd+=.35*smooth(glm::radians(70.),glm::radians(140.),absAlpha);
    glm::dvec3 liftDirection=glm::cross(right,direction);
    if(glm::length(liftDirection)>1e-8)liftDirection=glm::normalize(liftDirection);else liftDirection=glm::dvec3(0);
    const double longitudinal=std::max(0.,1-std::pow(std::sin(f.beta),2));
    const double pressureArea=f.dynamicPressure*p.area;
    f.lift=liftDirection*(pressureArea*f.cl*longitudinal);
    f.drag=-direction*(pressureArea*f.cd);
    f.side=-right*(pressureArea*p.sideForce*f.beta);
    const double spool=p.fighter?s.engineSpool*(.65+.35*smooth(.80,1.,s.engineSpool)):s.engineSpool;
    f.thrust=forward*(u.engineOn?(p.transport()?spool:u.throttle)*unitThrust(speed,f.density):0.);
    f.gravity={0,-p.mass*p.gravity,0};
    const double inv2V=1/(2*std::max(speed,10.));
    const double pitchRate=s.angularVelocity.x,rollRate=-s.angularVelocity.z,yawRate=-s.angularVelocity.y;
    const double authority=p.fighter?std::clamp(std::pow(150./std::max(150.,speed),2),.04,1.):1.;
    const double cm=p.pitchBias-p.pitchStability*f.alpha+p.elevatorPower*std::clamp(u.pitch*authority+u.trim,-1.,1.)-p.pitchDamping*pitchRate*p.chord*inv2V
        -p.stallPitch*f.stallBlend*(f.alpha>=0?1:-1);
    const double cr=p.aileronPower*u.roll*authority-p.dihedral*f.beta-p.rollDamping*rollRate*p.span*inv2V;
    const double cy=p.rudderPower*u.yaw*authority+p.yawStability*f.beta-p.yawDamping*yawRate*p.span*inv2V-p.adverseYaw*u.roll*authority;
    f.moment={pressureArea*p.chord*cm,-pressureArea*p.span*cy,-pressureArea*p.span*cr};
    f.moment+=u.disturbanceMoment;
    return f;
}
glm::dvec3 FlightDynamics::angularAcceleration(const FlightState& s,const FlightForces& f)const{
    const auto angularMomentum=parameters_.inertia*s.angularVelocity;
    return (f.moment-glm::cross(s.angularVelocity,angularMomentum))/parameters_.inertia;
}
glm::dquat FlightDynamics::integrateOrientation(glm::dquat q,glm::dvec3 omega,double dt){
    const double speed=glm::length(omega);
    if(speed>1e-12)q=q*glm::angleAxis(speed*dt,omega/speed);
    return glm::normalize(q);
}
void FlightDynamics::substep(double dt,const FlightInputs& command){
    auto u=command;
    if(parameters_.transport())state_.engineSpool=glm::mix(state_.engineSpool,u.engineOn?u.throttle:0.,1-std::exp(-dt/(parameters_.fighter?3.5:2.5)));
    const double response=1-std::exp(-dt/parameters_.servoSeconds);
    state_.surfaces=glm::mix(state_.surfaces,glm::dvec3(u.pitch,u.roll,u.yaw),response);
    u.pitch=state_.surfaces.x;u.roll=state_.surfaces.y;u.yaw=state_.surfaces.z;
    const auto first=forces(state_,u);const auto a=first.total()/parameters_.mass;
    FlightState mid=state_;
    mid.position+=state_.velocity*(dt*.5);mid.velocity+=a*(dt*.5);
    mid.angularVelocity+=angularAcceleration(state_,first)*(dt*.5);
    mid.orientation=integrateOrientation(state_.orientation,state_.angularVelocity,dt*.5);
    const auto half=forces(mid,u);
    state_.position+=mid.velocity*dt;state_.velocity+=half.total()/parameters_.mass*dt;
    state_.angularVelocity+=angularAcceleration(mid,half)*dt;
    state_.orientation=integrateOrientation(state_.orientation,mid.angularVelocity,dt);
    state_.seconds+=dt;
}
void FlightDynamics::step(double dt,const FlightInputs& input){
    if(!std::isfinite(dt)||dt<0||dt>.25)throw std::invalid_argument("Flight dt must be finite in 0..0.25s");
    const auto u=checked(input);if(dt==0)return;
    const int count=static_cast<int>(std::ceil(dt*240.-1e-9));
    for(int i=0;i<count;++i)substep(dt/count,u);
    setState(state_); // Normalise and reject a divergent/non-finite state immediately.
}
void FlightDynamics::spawn(const std::string& scenario){
    if(scenario!="cruise"&&scenario!="glide"&&scenario!="stall"&&scenario!="banked")throw std::invalid_argument("Scenario must be cruise, glide, stall or banked");
    const auto& p=parameters_;state_={};spawnInputs_={};
    state_.position={p.spawnXZ.x,seaLevel_+p.spawnAltitude,p.spawnXZ.z};
    const double rho=densityAt(p.spawnAltitude),weight=p.mass*p.gravity;
    double speed=p.spawnSpeed,alpha=0,gamma=0,bank=scenario=="banked"?glm::radians(25.):0;
    if(scenario=="glide"){
        const double k=1/(glm::pi<double>()*p.efficiency*(p.span*p.span/p.area));
        const double targetCL=std::sqrt((p.cd0+p.windmillDrag)/k);
        alpha=std::clamp((targetCL-p.cl0)/p.clAlpha,glm::radians(-8.),glm::radians(p.stallAngle-2.));
        const double cl=p.cl0+p.clAlpha*alpha,cd=p.cd0+p.windmillDrag+k*cl*cl;
        gamma=-std::atan2(cd,cl);speed=std::sqrt(2*weight*std::cos(gamma)/(std::max(rho,.001)*p.area*std::max(cl,.05)));
        spawnInputs_.engineOn=false;spawnInputs_.throttle=0;
    }else if(scenario=="stall"){
        alpha=glm::radians(p.stallAngle+p.stallTransition+2);speed=26;spawnInputs_.throttle=.18;
    }else{
        const double qa=.5*rho*speed*speed*p.area,k=1/(glm::pi<double>()*p.efficiency*(p.span*p.span/p.area));
        double lo=glm::radians(-8.),hi=glm::radians(p.stallAngle-2.);
        for(int i=0;i<60;++i){const double a=(lo+hi)*.5,cl=p.cl0+p.clAlpha*a,drag=qa*(p.cd0+k*cl*cl);
            if(qa*cl*std::cos(bank)+drag*std::tan(a)<weight)lo=a;else hi=a;}
        alpha=(lo+hi)*.5;
        const double cl=p.cl0+p.clAlpha*alpha,drag=qa*(p.cd0+k*cl*cl);
        spawnInputs_.throttle=std::clamp(drag/(std::max(.1,std::cos(alpha))*std::max(1.,unitThrust(speed,rho))),0.,1.);
        if(p.fighter){const double requested=spawnInputs_.throttle;double a=0,b=1;for(int i=0;i<40;++i){const double value=(a+b)*.5;if(value*(.65+.35*smooth(.8,1.,value))<requested)a=value;else b=value;}spawnInputs_.throttle=(a+b)*.5;}
    }
    state_.engineSpool=spawnInputs_.throttle;
    spawnInputs_.trim=scenario=="stall"?0:std::clamp((p.pitchStability*alpha-p.pitchBias)/p.elevatorPower,-.5,.5);
    const auto heading=glm::angleAxis(-glm::radians(p.spawnHeading),glm::dvec3(0,1,0));
    state_.orientation=glm::normalize(heading*glm::angleAxis(alpha+gamma,glm::dvec3(1,0,0))*glm::angleAxis(bank,glm::dvec3(0,0,-1)));
    state_.velocity=wind_+heading*glm::dvec3(0,speed*std::sin(gamma),-speed*std::cos(gamma));
}
FlightTelemetry FlightDynamics::telemetry(const FlightInputs& input)const{
    auto u=checked(input);u.pitch=state_.surfaces.x;u.roll=state_.surfaces.y;u.yaw=state_.surfaces.z;
    const auto f=forces(state_,u);const auto& s=state_;FlightTelemetry t;
    t.seconds=s.seconds;t.tas=glm::length(f.airVelocity);t.eas=parameters_.density0>0?t.tas*std::sqrt(f.density/parameters_.density0):0;
    t.groundSpeed=std::hypot(s.velocity.x,s.velocity.z);t.altitudeMSL=s.position.y-seaLevel_;t.verticalSpeed=s.velocity.y;
    const auto right=s.orientation*glm::dvec3(1,0,0),up=s.orientation*glm::dvec3(0,1,0),forward=s.orientation*glm::dvec3(0,0,-1);
    t.alphaDeg=glm::degrees(f.alpha);t.betaDeg=glm::degrees(f.beta);
    t.pitchDeg=glm::degrees(std::asin(std::clamp(forward.y,-1.,1.)));t.bankDeg=glm::degrees(std::atan2(-right.y,up.y));
    t.headingDeg=std::fmod(glm::degrees(std::atan2(forward.x,-forward.z))+360.,360.);
    t.normalG=parameters_.gravity>0?glm::dot(f.total()-f.gravity,up)/(parameters_.mass*parameters_.gravity):0;
    t.liftN=(f.cl>=0?1:-1)*glm::length(f.lift);
    t.dragN=glm::length(f.drag);t.thrustN=glm::length(f.thrust);t.cl=f.cl;t.cd=f.cd;t.dynamicPressure=f.dynamicPressure;t.density=f.density;
    const double maxCL=parameters_.cl0+parameters_.clAlpha*glm::radians(parameters_.stallAngle)+parameters_.flapLift*u.flaps;
    t.stallSpeed=std::sqrt(2*parameters_.mass*parameters_.gravity/std::max(f.density*parameters_.area*maxCL,1e-8));
    t.bodyRatesDeg=glm::degrees(glm::dvec3(s.angularVelocity.x,-s.angularVelocity.z,-s.angularVelocity.y));
    t.wind=wind_;t.velocity=s.velocity;t.throttle=u.throttle;t.trim=u.trim;t.flaps=u.flaps;t.gear=u.gear;t.engineOn=u.engineOn;
    t.stalled=std::abs(t.alphaDeg)>parameters_.stallAngle&&t.tas>2;
    t.stallWarning=std::abs(t.alphaDeg)>parameters_.stallAngle*.85&&t.tas>2;return t;
}
}
