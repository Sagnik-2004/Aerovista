#include "flight/FlightSimulation.hpp"
#include "world/Region.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace av {
void FlightSimulation::spawnAtAirport(const std::string& scenario,std::size_t airportIndex){
    if(!world().expanded())throw std::invalid_argument("Regional starts require the expanded world");
    const auto& airport=regionAirports().at(airportIndex);
    spawn(scenario);
    auto state=flight_.state();
    if(parameters().transport()){
        if(scenario=="runway")state.position.z=airport.halfLength-150;
        else if(scenario=="approach")state.position.z=airport.halfLength+1600;
    }
    if(scenario=="runway")state.position.y*=parameters().bodyScale.y;
    state.position+=glm::dvec3(airport.centre.x,airport.elevation,airport.centre.y);
    flight_.setState(state);
}
void FlightSimulation::spawn(const std::string& scenario){
    systems_={};ground_.reset(false);
    const bool jet=parameters().transport();
    if(scenario=="runway"||scenario=="approach"||scenario=="hangar"){
        flight_.spawn("cruise");auto s=flight_.state();s.seconds=0;s.angularVelocity={0,0,0};s.surfaces={0,0,0};
        s.orientation={1,0,0,0};s.position={0,1.105,225};s.velocity={0,0,0};
        initial_={};initial_.trim=0;initial_.throttle=0;initial_.gear=1;
        if(scenario=="approach"){
            s.position={0,35,500};s.velocity=flight_.wind()+glm::dvec3(0,-2.3,-32);
            s.orientation=glm::angleAxis(glm::radians(2.),glm::dvec3(1,0,0));
            systems_.flaps=jet?1.:.5;initial_.flaps=systems_.flaps;initial_.throttle=.20;initial_.trim=.16;
        }else {
            ground_.reset(true);
            if(scenario=="hangar"){
                s.position={48,1.11,world().expanded()?-278.:22.};
                s.orientation=glm::angleAxis(glm::half_pi<double>(),glm::dvec3(0,1,0));
                initial_.engineOn=false;
            }
        }
        flight_.setState(s);
        if(jet){
            s.position={0,3.034,1250};s.velocity={0,0,0};s.engineSpool=0;
            if(scenario=="hangar"){s.position={160,3.034,22};s.orientation=glm::angleAxis(glm::half_pi<double>(),glm::dvec3(0,1,0));}
            if(scenario=="approach"){
                s.position={0,125,3000};s.velocity=flight_.wind()+glm::dvec3(0,-3.5,-72);
                s.orientation=glm::angleAxis(glm::radians(.8),glm::dvec3(1,0,0));
                initial_.throttle=.42;initial_.trim=.10;s.engineSpool=.42;
            }
            flight_.setState(s);
        }
    }else{flight_.spawn(scenario);initial_=flight_.spawnInputs();systems_.gear=parameters().fixedGear?1:0;systems_.gearDown=parameters().fixedGear;}
}
void FlightSimulation::step(double dt,FlightInputs input,const GroundControls& controls){
    if(!std::isfinite(dt)||dt<0||dt>.25)throw std::invalid_argument("Invalid simulation step");
    if(!std::isfinite(controls.brake)||!std::isfinite(controls.steering))throw std::invalid_argument("Invalid ground control");
    if(ground_.report().crashed||dt==0)return;
    const int count=static_cast<int>(std::ceil(dt*240.-1e-9));const double h=dt/count;
    for(int i=0;i<count;++i){
        systems_.gearInhibited=ground_.report().onGround&&!controls.gearDown;
        systems_.gearDown=parameters().fixedGear||controls.gearDown||systems_.gearInhibited;
        systems_.gear=glm::mix(systems_.gear,systems_.gearDown?1.:0.,1-std::exp(-2.5*h));
        systems_.flaps=glm::mix(systems_.flaps,std::clamp(controls.flapDetent,0,2)*.5,1-std::exp(-4*h));
        const double speed=glm::length(flight_.state().velocity);
        const double target=std::clamp(controls.steering,-1.,1.)*(parameters().transport()?58.:42.)/(1+speed*speed/81.);
        systems_.steeringDeg=glm::mix(systems_.steeringDeg,target,1-std::exp(-12*h));
        input.gear=systems_.gear;input.flaps=systems_.flaps;
        const auto before=flight_.state();flight_.step(h,input);ground_.resolve(flight_,before,h,systems_,controls);
        if(ground_.report().crashed){flight_.setState(before);return;}
        const auto forward=flight_.state().orientation*glm::dvec3(0,0,-1);
        if(ground_.report().onGround)systems_.wheelAngle=std::fmod(systems_.wheelAngle+glm::dot(flight_.state().velocity,forward)*h/.285,glm::two_pi<double>());
    }
}
FlightTelemetry FlightSimulation::telemetry(FlightInputs input)const{input.gear=systems_.gear;input.flaps=systems_.flaps;auto t=flight_.telemetry(input);if(parameters().gravity>0)t.normalG+=glm::dot(ground().reaction,state().orientation*glm::dvec3(0,1,0))/(parameters().mass*parameters().gravity);return t;}
}
