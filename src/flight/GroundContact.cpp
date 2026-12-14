#include "flight/GroundContact.hpp"
#include <algorithm>
#include <cmath>
#include <vector>
namespace av {
void GroundContact::reset(bool ground){report_={};report_.onGround=ground;wasGround_=ground;departed_=!ground;clearTime_=0;}
void GroundContact::resolve(FlightDynamics& flight,const FlightState& before,double dt,const AircraftSystems& sys,const GroundControls& input){
    if(report_.crashed)return;
    auto s=flight.state();const auto& p=flight.parameters();const auto q=s.orientation;
    const auto impact=[&](const std::string& reason,glm::dvec3 point,const Surface& surface,bool wall=false,const ObstacleHit* hit=nullptr){
        report_.impactPoint=point;report_.impactVelocity=s.velocity;report_.impactWater=!wall&&surface.kind==SurfaceKind::Water;
        report_.impactNormal=wall&&glm::length(s.velocity)>.01?-glm::normalize(s.velocity):surface.normal;
        if(hit){report_.impactPoint=hit->point;report_.impactNormal=hit->normal;report_.impactStructure=!hit->light;report_.structureCentre=hit->centre;report_.structureHalf=hit->half;}
        crash(reason);
    };
    const auto omegaWorld=[&](){return q*s.angularVelocity;};
    const auto inverseInertia=[&](glm::dvec3 v){return q*((glm::conjugate(q)*v)/p.inertia);};
    const auto velocityAt=[&](glm::dvec3 arm){return s.velocity+glm::cross(omegaWorld(),arm);};
    const auto impulse=[&](glm::dvec3 arm,glm::dvec3 j){s.velocity+=j/p.mass;s.angularVelocity+=glm::conjugate(q)*inverseInertia(glm::cross(arm,j));};
    const auto effectiveMass=[&](glm::dvec3 arm,glm::dvec3 dir){return 1./p.mass+glm::dot(dir,glm::cross(inverseInertia(glm::cross(arm,dir)),arm));};
    // A pole can pass between point probes. Sweep the full airframe against
    // light fixtures only, using the same spatial cells as other scenery.
    std::array<LightContactHull,18> hull{};std::size_t hullCount=0;
    const auto addHull=[&](glm::dvec3 centre,glm::dvec3 half,bool tyre=false){hull[hullCount++]={centre*p.bodyScale,half*p.bodyScale,tyre};};
    if(p.fighter){addHull(glm::dvec3(0)/p.bodyScale,glm::dvec3(1,.7,7.8)/p.bodyScale);addHull(glm::dvec3(0,0,1)/p.bodyScale,glm::dvec3(5.5,.20,2.1)/p.bodyScale);}
    else if(p.transport()){
        addHull({0,0,-1},{1.8,1.7,18.9});
        addHull({0,.45,3.5},{17.65,.35,4});
        addHull({0,4.7,17},{.22,4.1,2.6});addHull({0,1.5,17},{5,.3,3});
        for(double side:{-1.,1.}){addHull({side*5.2,-1.2,-5},{1.15,1.15,2.7});
            if(p.engines==4)addHull({side*10.2,-1.5,-2},{1.15,1.15,2.7});}
    }else{
        addHull({0,0,.4},{.70,.52,3.85});addHull({0,p.mass<900?-.22:.53,.1},{4.7,.18,1});
        addHull({0,.8,3.7},{.13,.9,1});addHull({0,.1,4.1},{1.7,.18,.8});
        addHull({0,0,-3.26},{.10,1,.12});
    }
    auto wheels=p.transport()?
        std::array<glm::dvec3,3>{glm::dvec3(-2.7,-3.009,.4),{2.7,-3.009,.4},{0,-3.009,-16.3}}:
        std::array<glm::dvec3,3>{glm::dvec3(-1.05,-wheelDepth,.30),{1.05,-wheelDepth,.30},{0,-wheelDepth,-1.9}};
    if(p.customWheels)for(int i=0;i<3;++i)wheels[i]=p.wheelsMetres[i]/p.bodyScale;
    if(sys.gear>.97)for(const auto& wheel:wheels){const double radius=p.transport()?.31:.14;
        addHull(wheel+glm::dvec3(0,radius,0),{p.transport()?.35:.16,radius,radius},true);}
    ObstacleHit light;
    if(world_.traceLights(before.position,s.position,q,hull.data(),hullCount,light)){
        impact("Light fixture / pole collision. Press R to reset.",light.point,world_.sample(light.point.x,light.point.z),true,&light);return;
    }
    // Airframe probes are distinct from wheel contacts: a belly/wing/nose strike crashes.
    auto body=p.transport()?
        std::array<glm::dvec3,8>{glm::dvec3(0,-1.8,0),{0,0,-19},{0,1,17},{-17.5,.6,4},{17.5,.6,4},{-5.2,-2.05,-5},{5.2,-2.05,-5},{0,8.5,17}}:
        std::array<glm::dvec3,8>{glm::dvec3(0,-.50,-.1),{0,.1,-3.25},{0,.4,3.4},{-4.35,-.08,.1},{4.35,-.08,.1},{0,1.05,-.5},{0,1.45,2.5},{0,.1,0}};
    if(p.fighter){const std::array<glm::dvec3,8> points={glm::dvec3(0,-.8,0),{0,0,-8.4},{0,1.5,6.5},{-5.4,0,1},{5.4,0,1},{-.8,-.9,7.4},{.8,-.9,7.4},{0,2.3,6}};for(int i=0;i<8;++i)body[i]=points[i]/p.bodyScale;}
    for(const auto raw:body){const auto local=raw*p.bodyScale;const auto at=s.position+q*local;const auto from=before.position+before.orientation*local;
        const auto surface=world_.sample(at.x,at.z,at.y+.2);
        ObstacleHit wall;if(world_.trace(from,at,.12,wall)){impact("Scenery / hangar collision. Press R to reset.",at,surface,true,&wall);return;}
        if(surface.valid&&at.y-.10<surface.height){impact(surface.kind==SurfaceKind::Water?"Water impact. Press R to reset.":"Airframe strike / gear-up landing. Press R to reset.",at,surface);return;}
    }
    struct Contact{glm::dvec3 arm,n,forward,side;double distance,normal=0,longitudinal=0,lateral=0,mu=0;bool main=false,tail=false;};
    std::vector<Contact> contacts;contacts.reserve(6);
    report_.tailContact=false;report_.contacts=0;report_.normalForce=0;report_.reaction={0,0,0};report_.maxPenetration=0;report_.brake=std::clamp(input.parkingBrake?1.:input.brake,0.,1.);
    if(sys.gear>.97)for(int i=0;i<3;++i){
        const auto arm=q*(wheels[i]*p.bodyScale),at=s.position+arm;const auto surface=world_.sample(at.x,at.z,at.y+.2);
        if(!surface.valid)continue;
        const double distance=(at.y-surface.height)*surface.normal.y;
        if(distance>.025)continue;
        if(surface.kind==SurfaceKind::Water){impact("Water impact. Press R to reset.",at,surface);return;}
        const double sink=-glm::dot(velocityAt(arm),surface.normal);
        if(sink>5){report_.lastTouchdownSpeed=sink;impact("Hard landing (>5 m/s wheel impact). Press R to reset.",at,surface);return;}
        if(!wasGround_&&departed_)report_.lastTouchdownSpeed=std::max(0.,sink);
        auto forward=q*glm::dvec3(0,0,-1);forward-=surface.normal*glm::dot(forward,surface.normal);
        if(glm::length(forward)<1e-6)forward={0,0,-1};else forward=glm::normalize(forward);
        if(i==2)forward=glm::angleAxis(-glm::radians(sys.steeringDeg),surface.normal)*forward;
        const auto side=glm::normalize(glm::cross(forward,surface.normal));
        const bool hard=surface.kind==SurfaceKind::Runway||surface.kind==SurfaceKind::Apron;
        contacts.push_back({arm,surface.normal,forward,side,distance,0,0,0,hard?.75:.45,i<2});
        report_.maxPenetration=std::max(report_.maxPenetration,std::max(0.,-distance));
    }
    // The adapted C172 tail extends to body Z=4.67 m. These conservative
    // lower support points cover the elevator's animated downward excursion.
    // A gentle skid reaction limits rotation while the wheels remain near the
    // runway. A fast strike still damages the airframe.
    auto tail=p.transport()?
        std::array<glm::dvec3,3>{glm::dvec3(0,.3,19.5),{-4.8,1.5,18.8},{4.8,1.5,18.8}}:
        std::array<glm::dvec3,3>{glm::dvec3(0,-.32,4.8),{-1.45,-.32,4.6},{1.45,-.32,4.6}};
    if(p.fighter)tail={glm::dvec3(0,-.1,8.4)/p.bodyScale,glm::dvec3(-3.8,-.1,7.8)/p.bodyScale,glm::dvec3(3.8,-.1,7.8)/p.bodyScale};
    for (const auto raw : tail) {
        const auto local=raw*p.bodyScale;
        const auto arm=q*local,at=s.position+arm;
        const auto from=before.position+before.orientation*local;
        const auto surface=world_.sample(at.x,at.z,at.y+.2);
        ObstacleHit wall;if(world_.trace(from,at,.12,wall)){impact("Tail / hangar collision. Press R to reset.",at,surface,true,&wall);return;}
        if(!surface.valid)continue;
        const double distance=(at.y-surface.height)*surface.normal.y;
        if(distance>.025)continue;
        if(surface.kind==SurfaceKind::Water){impact("Water impact. Press R to reset.",at,surface);return;}
        if(-glm::dot(velocityAt(arm),surface.normal)>3.){
            impact("Hard tail strike. Press R to reset.",at,surface);return;
        }
        auto forward=q*glm::dvec3(0,0,-1);
        forward-=surface.normal*glm::dot(forward,surface.normal);
        if(glm::length(forward)<1e-6)forward={0,0,-1};else forward=glm::normalize(forward);
        contacts.push_back({arm,surface.normal,forward,glm::normalize(glm::cross(forward,surface.normal)),
                            distance,0,0,0,.05,false});
        contacts.back().tail=true;
        report_.maxPenetration=std::max(report_.maxPenetration,std::max(0.,-distance));
    }
    // Projected Gauss-Seidel impulses; accumulated normal/friction impulses are clamped.
    // No restitution at landing speeds: tyres are deliberately inelastic.
    for(int iteration=0;iteration<12;++iteration)for(auto& c:contacts){
        const double bias=std::min(.3,.15*std::max(0.,-c.distance-.001)/dt);
        const double old=c.normal;c.normal=std::max(0.,old+(bias-glm::dot(velocityAt(c.arm),c.n))/effectiveMass(c.arm,c.n));
        impulse(c.arm,(c.normal-old)*c.n);
        const bool grass=c.mu<.6;const double rolling=grass?.055:.015;
        const double longMu=c.main?rolling+report_.brake*c.mu:rolling;
        const double oldLong=c.longitudinal,oldSide=c.lateral;
        c.longitudinal-=glm::dot(velocityAt(c.arm),c.forward)/effectiveMass(c.arm,c.forward);
        c.lateral-=glm::dot(velocityAt(c.arm),c.side)/effectiveMass(c.arm,c.side);
        const double maxLong=longMu*c.normal,maxSide=c.mu*c.normal;
        c.longitudinal=std::clamp(c.longitudinal,-maxLong,maxLong);c.lateral=std::clamp(c.lateral,-maxSide,maxSide);
        const double ratio=std::hypot(c.longitudinal/std::max(maxLong,1e-10),c.lateral/std::max(maxSide,1e-10));
        if(ratio>1){c.longitudinal/=ratio;c.lateral/=ratio;}
        impulse(c.arm,(c.longitudinal-oldLong)*c.forward+(c.lateral-oldSide)*c.side);
    }
    for(const auto& c:contacts){if(c.normal>1e-6){if(c.tail)report_.tailContact=true;else ++report_.contacts;}report_.normalForce+=c.normal/dt;report_.reaction+=(c.normal*c.n+c.longitudinal*c.forward+c.lateral*c.side)/dt;}
    // Small residual positional correction, separate from the velocity solve.
    double correction=0;glm::dvec3 normal{0,1,0};for(const auto& c:contacts)if(-c.distance>correction){correction=-c.distance;normal=c.n;}
    if(correction>.002)s.position+=normal*std::min(.02,.6*(correction-.002));
    flight.setState(s);
    report_.onGround=report_.contacts>0||report_.tailContact;report_.onRunway=world_.sample(s.position.x,s.position.z).kind==SurfaceKind::Runway;
    const auto surface=world_.sample(s.position.x,s.position.z);
    if(!report_.onGround&&surface.valid&&s.position.y-surface.height>(p.transport()?5.1:3.))clearTime_+=dt;else clearTime_=0;
    if(!departed_&&clearTime_>.4){departed_=true;++report_.takeoffs;}
    if(report_.onGround&&!wasGround_&&departed_){++report_.landings;departed_=false;}
    wasGround_=report_.onGround;
}
}
