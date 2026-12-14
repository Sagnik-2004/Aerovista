#include "flight/FlightDynamics.hpp"
#include "core/FixedStep.hpp"
#include <glm/gtc/constants.hpp>
#include <fstream>
#include <iostream>
#include <chrono>
#include <cmath>
#include <limits>
#include <stdexcept>
namespace {
void check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
void near(double a,double b,double eps,const char* message){check(std::abs(a-b)<eps,message);}
void near(glm::dvec3 a,glm::dvec3 b,double eps,const char* message){check(glm::length(a-b)<eps,message);}
template<class F>void rejects(F&& f,const char* message){bool rejected=false;try{f();}catch(const std::exception&){rejected=true;}check(rejected,message);}
double energy(const av::FlightDynamics& m){const auto& s=m.state();const auto& p=m.parameters();return p.mass*p.gravity*s.position.y+.5*p.mass*glm::dot(s.velocity,s.velocity)+.5*glm::dot(p.inertia*s.angularVelocity,s.angularVelocity);}
void run(av::FlightDynamics& m,av::FlightInputs u,double seconds){for(int i=0;i<static_cast<int>(seconds*120+.5);++i)m.step(1./120.,u);}
}
int main(){
    try{
        av::FlightDynamics model;auto u=model.spawnInputs();const auto start=model.state();const auto t=model.telemetry(u);const auto f=model.forces(start,u);
        near(t.altitudeMSL,600,1e-8,"Default spawn not airborne at configured MSL");near(t.tas,47,1e-8,"Spawn TAS wrong");
        check(glm::length(f.total())<1e-5,"Trimmed spawn forces are not balanced");check(glm::length(f.moment)<1e-6,"Trimmed spawn moment not balanced");
        near(glm::dot(f.lift,f.airVelocity),0,1e-6,"Lift not perpendicular to relative velocity");check(glm::dot(f.drag,f.airVelocity)<0,"Drag adds translational energy");
        check(f.gravity.y<0&&f.thrust.z<0,"Gravity/thrust coordinate signs wrong");
        run(model,u,30);near(model.state().position.y,start.position.y,.02,"Hands-off trimmed cruise drifts in altitude");near(model.telemetry(u).tas,47,.005,"Trimmed cruise speed drifts");
        av::FlightDynamics windy;windy.setWind({8,0,-5});windy.spawn();const auto wu=windy.spawnInputs();
        const auto wf=windy.forces(windy.state(),wu);near(wf.total(),f.total(),1e-7,"Wind-relative force invariance failed");
        run(windy,wu,30);near(windy.state().position-model.state().position,glm::dvec3(8,0,-5)*30.,.001,"Uniform horizontal wind must advect the flight path");
        near(windy.telemetry(wu).tas,model.telemetry(u).tas,1e-6,"Wind confused ground speed with airspeed");
        // Positive pitch raises the nose, positive pilot roll lowers the right wing, right yaw turns toward +X.
        const auto pitch=av::FlightDynamics::integrateOrientation({1,0,0,0},{1,0,0},.2);
        const auto roll=av::FlightDynamics::integrateOrientation({1,0,0,0},{0,0,-1},.2);
        const auto yaw=av::FlightDynamics::integrateOrientation({1,0,0,0},{0,-1,0},.2);
        check((pitch*glm::dvec3(0,0,-1)).y>0&&(roll*glm::dvec3(1,0,0)).y<0&&(yaw*glm::dvec3(0,0,-1)).x>0,"Quaternion body-axis convention wrong");
        av::FlightDynamics control;auto c=control.spawnInputs();const auto base=control.forces(control.state(),c).moment;
        c.pitch=.5;check(control.forces(control.state(),c).moment.x>base.x,"Elevator moment sign");c=control.spawnInputs();c.roll=.5;check(control.forces(control.state(),c).moment.z<base.z,"Aileron moment sign");c=control.spawnInputs();c.yaw=.5;check(control.forces(control.state(),c).moment.y<base.y,"Rudder moment sign");
        c=control.spawnInputs();c.engineOn=false;near(glm::length(control.forces(control.state(),c).thrust),0,1e-12,"Engine cutoff still creates thrust");
        auto state=control.state();state.velocity=glm::dvec3(0);state.angularVelocity=glm::dvec3(0);control.setState(state);control.step(1./120.,c);
        check(control.state().velocity.y<0&&std::isfinite(control.telemetry(c).alphaDeg),"Zero-speed gravity/angle handling failed");
        av::FlightDynamics stalled;stalled.spawn("stall");const auto su=stalled.spawnInputs();check(stalled.telemetry(su).stalled,"High-AoA scenario not stalled");
        const auto post=stalled.forces(stalled.state(),su);state=stalled.state();state.orientation=glm::angleAxis(glm::radians(14.),glm::dvec3(1,0,0));const auto pre=stalled.forces(state,su);
        check(post.cl<pre.cl&&post.cd>pre.cd,"Stall did not reduce lift coefficient and increase drag");
        // A low-speed flight with small AoA is not classified as an AoA stall.
        state.orientation={1,0,0,0};state.velocity={0,0,-15};stalled.setState(state);check(!stalled.telemetry(su).stalled,"Stall classification incorrectly uses only speed");
        stalled.spawn("stall");auto recover=stalled.spawnInputs();recover.pitch=-.35;recover.throttle=1;run(stalled,recover,3);
        check(!stalled.telemetry(recover).stalled&&stalled.telemetry(recover).tas>26,"Stall recovery did not regain unstalled airflow");
        av::FlightDynamics glide;glide.spawn("glide");const auto gu=glide.spawnInputs();const double initialEnergy=energy(glide),initialHeight=glide.state().position.y;
        run(glide,gu,30);check(glide.state().position.y<initialHeight-40,"Engine-off glide does not descend");check(glide.telemetry(gu).tas>20,"Glide lost all forward airspeed");check(energy(glide)<initialEnergy-100000,"Unpowered glide did not dissipate energy");
        av::FlightDynamics banked;banked.spawn("banked");auto bu=banked.spawnInputs();run(banked,bu,3);
        check(banked.state().velocity.x>1&&banked.telemetry(bu).headingDeg>1&&banked.telemetry(bu).headingDeg<90,"Banked lift did not produce a natural right turn");
        // Free rigid-body rotation conserves angular energy to integration tolerance.
        av::FlightParameters vacuum;vacuum.density0=0;vacuum.gravity=0;av::FlightDynamics free(vacuum);
        state={};state.velocity={1,2,3};state.angularVelocity={.3,.5,.7};free.setState(state);auto off=free.spawnInputs();off.engineOn=false;
        const double before=energy(free);run(free,off,10);near(energy(free),before,.01,"Torque-free rotational energy drift");near(free.state().position,{10,20,30},1e-7,"Force-free translation wrong");near(glm::length(free.state().orientation),1,1e-12,"Quaternion norm drift");
        av::FlightState reference;
        for(int fps:{16,30,60,144}){
            av::FlightDynamics sim;auto input=sim.spawnInputs();input.roll=.12;av::FixedStep clock(120,8);
            for(int i=0;i<fps*10;++i)clock.advance(1./fps,[&](double dt){sim.step(dt,input);});
            check(clock.ticks()==1200,"Fixed-step count changed with render FPS");
            if(fps==16)reference=sim.state();else{near(sim.state().position,reference.position,1e-8,"Physics depends on render FPS");near(sim.state().angularVelocity,reference.angularVelocity,1e-10,"Rates depend on render FPS");}
        }
        av::FlightDynamics stress;auto input=stress.spawnInputs();input.throttle=1;
        for(int i=0;i<24000;++i){input.pitch=.8*std::sin(i*.007);input.roll=.9*std::sin(i*.003);input.yaw=.3*std::sin(i*.005);stress.step(1./120.,input);}
        near(glm::length(stress.state().orientation),1,1e-12,"Long control run loses quaternion norm");
        rejects([&]{stress.step(-1,input);},"Negative dt accepted");rejects([&]{stress.step(.5,input);},"Oversized direct dt accepted");
        rejects([&]{stress.setWind({std::numeric_limits<double>::quiet_NaN(),0,0});},"NaN wind accepted");
        input.pitch=std::numeric_limits<double>::quiet_NaN();rejects([&]{stress.step(.01,input);},"NaN command accepted");
        const auto path=std::filesystem::temp_directory_path()/("av-flight-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".ini");
        {std::ofstream out(path);out<<"[aircraft]\nmass_kg=1000\n[wind]\nx_mps=5\n";}
        const auto params=av::FlightParameters::load(path);near(params.mass,1000,1e-9,"Flight configuration ignored");near(params.wind.x,5,1e-9,"Configured wind ignored");
        for(const auto* bad:{"[aircraft]\nmass_kg=0\n","[wind]\nx_mps=nan\n","[aero]\ncl0=.2\ncl0=.3\n","[engine]\nunknown=1\n"}){
            {std::ofstream out(path);out<<bad;}rejects([&]{av::FlightParameters::load(path);},"Invalid aircraft config accepted");}
        std::filesystem::remove(path);
        std::cout<<"PASS: 6DOF trim, wind invariance/advection, lift/drag/force signs, quaternion axes, moments, zero-speed gravity, AoA stall/recovery, glide energy, banked turning, torque-free invariants, render-rate independence, 200s stress and config validation\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
