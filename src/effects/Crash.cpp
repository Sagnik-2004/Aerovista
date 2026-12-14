#include "effects/Crash.hpp"
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <cmath>
namespace av {
namespace {
float noise(int i){return std::sin(i*12.9898f+4.17f)*.5f+.5f;}
}
glm::vec3 CrashSequence::centre(int i,bool jet){
    static const glm::vec3 centres[sections]={{0,0,0},{0,.4f,-14},{0,.5f,12},{-10,.4f,2},{10,.4f,2},{-5.2f,-1.2f,-5},{5.2f,-1.2f,-5},{0,5,17},{-3,1.5f,17},{3,1.5f,17}};
    auto p=centres[std::clamp(i,0,sections-1)];if(!jet)p*=glm::vec3(.25f,.25f,.25f);return p;
}
int CrashSequence::section(glm::vec3 p,bool jet){
    if(!jet)p*=4.f;
    if(p.z>13&&p.y>3)return 7;
    if(p.z>13&&std::abs(p.x)>1.8f)return p.x<0?8:9;
    if(p.z< -2&&p.z> -8&&p.y<-.65f&&std::abs(p.x)>3.4f)return p.x<0?5:6;
    if(std::abs(p.x)>3.1f)return p.x<0?3:4;
    if(p.z< -9)return 1;
    if(p.z>8)return 2;
    return 0;
}
void CrashSequence::begin(const Transform& plane,glm::vec3 velocity,const GroundReport& report,bool jet){
    if(active_)return;
    active_=true;age_=0;transport_=jet;water_=report.impactWater;building_=report.impactStructure&&!water_;
    scale_=plane.scale;structureCentre_=report.structureCentre;structureHalf_=report.structureHalf;
    waterLevel_=report.impactPoint.y;groundLevel_=waterLevel_;damageRadius_=jet?12.f:4.5f;
    impact_=glm::vec3(report.impactPoint);normal_=glm::vec3(report.impactNormal);
    waterBlast_=impact_;waterDisturbances_={};enteredWater_={};nextWaterDisturbance_=0;
    if(glm::length(normal_)<.5f)normal_={0,1,0};else normal_=glm::normalize(normal_);
    severity_=std::clamp((glm::length(velocity)-4.f)/65.f,.06f,1.f);
    const auto reflected=water_?glm::vec3(velocity.x,std::min(velocity.y,-3.f),velocity.z):velocity-normal_*std::min(0.f,glm::dot(velocity,normal_))*1.08f;
    static const glm::vec3 half[sections]={{1.8f,1.7f,8.5f},{1.7f,1.6f,5.5f},{1.6f,1.7f,5.5f},{7.5f,.26f,4.f},{7.5f,.26f,4.f},{1.1f,1.1f,2.6f},{1.1f,1.1f,2.6f},{.15f,4.1f,2.5f},{2.5f,.18f,2.3f},{2.5f,.18f,2.3f}};
    for(int i=0;i<sections+shards;++i){
        auto& part=parts_[i];const auto local=i<sections?centre(i,jet):glm::vec3((noise(i*3)-.5f)*12,(noise(i*3+1)-.5f)*2,(noise(i*3+2)-.5f)*25)*(jet?1.f:.25f);
        part.position=plane.position+plane.rotation*(local*scale_);part.rotation=plane.rotation;
        const auto burst=glm::vec3(noise(i*7)-.5f,noise(i*7+1)*.8f,noise(i*7+2)-.5f);
        part.velocity=reflected*(i<3?.22f:.34f)+burst*(i<sections?7.f:20.f)*severity_;
        // Major sections retain mass; small skins tumble away from the impact.
        part.spin=glm::vec3(noise(i*5)-.5f,noise(i*5+1)-.5f,noise(i*5+2)-.5f)*(i<3?.6f:3.4f)*severity_;
        part.radius=i<sections?(i==0?(jet?1.4f:.45f):(jet?.65f:.22f)):.10f+noise(i)*.16f;
        part.half=i<sections?half[i]*scale_*(jet?1.f:.25f):glm::vec3(part.radius,.025f,part.radius);
        if(water_){part.velocity=reflected*.25f;part.velocity.y=-glm::clamp(std::abs(velocity.y)*.12f,.8f,3.5f);part.spin=i==0?glm::vec3(-.035f,0,.012f):part.spin*.25f;}
    }
    if(building_)for(int i=0;i<structuralShards;++i){auto& p=structure_[i];auto offset=glm::vec3(noise(i*11)-.5f,noise(i*11+1)-.5f,noise(i*11+2)-.5f)*damageRadius_*1.5f;if(glm::length(offset)>damageRadius_*.8f)offset=glm::normalize(offset)*damageRadius_*.8f;
        p.position=glm::clamp(impact_+offset,structureCentre_-structureHalf_+.1f,structureCentre_+structureHalf_-.1f)+normal_*.5f;
        p.velocity=normal_*(3+noise(i)*8)+glm::vec3(noise(i*4)-.5f,noise(i*4+1)*1.5f,noise(i*4+2)-.5f)*severity_*12.f;
        p.half=i%4?glm::vec3(.25f+noise(i)*.65f,.18f+noise(i+3)*.35f,.25f+noise(i+6)*.6f):glm::vec3(.6f,.035f,.85f);
        p.radius=.2f;p.spin=glm::vec3(noise(i*9),noise(i*9+1),noise(i*9+2))*4.f;p.rotation=glm::quat(1,0,0,0);
    }
}
void CrashSequence::step(float dt,const SurfaceWorld& world,glm::vec3 wind){
    if(!active_||dt<=0)return;
    dt=std::min(dt,.05f);const float previousAge=age_;age_+=dt;wind_=wind;groundLevel_=world.sample(impact_.x,impact_.z).height;
    if(water_&&severity_>.28f&&previousAge<3.2f&&age_>=3.2f){
        waterBlast_={parts_[0].position.x,waterLevel_,parts_[0].position.z};
        for(int i=1;i<sections+shards;++i){const float a=i*2.399963f;auto& p=parts_[i];
            p.velocity=parts_[0].velocity*.35f+glm::vec3(std::cos(a)*(7+noise(i)*6)*severity_,i<3?3+noise(i)*2:5+noise(i)*7,std::sin(a)*(7+noise(i+20)*6)*severity_);
            p.spin=glm::vec3(noise(i*3)-.5f,noise(i*3+1)-.5f,noise(i*3+2)-.5f)*(i<sections?1.3f:3.f);
        }
    }
    if(building_)world.breach(impact_,damageRadius_);
    for(std::size_t index=0;index<parts_.size();++index){auto& p=parts_[index];
        if(!fragmented()&&index>0)continue;
        if(!water_&&age_>45&&glm::length(p.velocity)<.1f)continue;
        if(building_&&index<3&&age_<1.4f){p.velocity={0,0,0};p.spin={0,0,0};continue;}
        const auto previous=p.position;
        if(water_){
            const bool floating=index>=sections&&(index-sections)%5==0;
            const auto rotation=glm::mat3_cast(p.rotation);
            const float extent=std::max(p.radius,glm::dot(glm::abs(glm::vec3(rotation[0].y,rotation[1].y,rotation[2].y)),p.half));
            const float wet=glm::clamp((waterLevel_-(p.position.y-extent))/(2*extent),0.f,1.f);
            if(index==0&&!fragmented()){
                const float target=waterLevel_+extent*.18f-std::max(0.f,age_-2.5f)*.20f;
                p.velocity.y+=((target-p.position.y)*4.f-p.velocity.y*5.f)*dt;
            }else p.velocity.y-=9.81f*(1-wet)*dt;
            if(fragmented()&&index>0&&index<sections){
                if(wet<.01f)enteredWater_[index]=false;
                if(wet>.05f&&!enteredWater_[index]&&p.velocity.y<-.5f){enteredWater_[index]=true;waterDisturbances_[nextWaterDisturbance_++%waterDisturbances_.size()]={{p.position.x,waterLevel_,p.position.z},age_,glm::clamp(std::abs(p.velocity.y)*.18f,.3f,1.f)};}
            }
            if(wet>0){
                if(floating)p.velocity.y+=(waterLevel_-.06f-p.position.y)*9.f*dt-p.velocity.y*5.f*dt;
                else if(fragmented()&&age_>4.4f){const float rate=index<3?.20f:index==5||index==6?.45f:.28f;
                    const float target=waterLevel_+extent*.12f-std::max(0.f,age_-(index==0?2.5f:5.f))*rate;
                    p.velocity.y+=((target-p.position.y)*1.8f-p.velocity.y*3.5f)*wet*dt;
                }else if(fragmented())p.velocity.y*=std::exp(-.4f*wet*dt);
                p.velocity.x*=std::exp(-1.2f*wet*dt);p.velocity.z*=std::exp(-1.2f*wet*dt);p.spin*=std::exp(-.55f*wet*dt);p.velocity+=glm::vec3(wind.x,0,wind.z)*.015f*wet*dt;
            }
            p.position+=p.velocity*dt;p.position.y=std::max(p.position.y,waterLevel_-80.f);
            const float spin=glm::length(p.spin);if(spin>.001)p.rotation=glm::normalize(glm::angleAxis(spin*dt,p.spin/spin)*p.rotation);continue;
        }
        p.velocity.y-=9.81f*dt;
        auto next=p.position+p.velocity*dt;
        ObstacleHit hit;
        if(world.trace(glm::dvec3(previous),glm::dvec3(next),p.radius*.3f,hit)){
            const auto n=glm::vec3(hit.normal);p.velocity-=n*std::min(0.f,glm::dot(p.velocity,n))*1.12f;p.spin*=.65f;next=glm::vec3(hit.point)+n*.025f;
        }
        float penetration=0;glm::vec3 arm{0},n{0,1,0};
        for(int corner=0;corner<8;++corner){
            const auto offset=p.rotation*(p.half*glm::vec3(corner&1?1:-1,corner&2?1:-1,corner&4?1:-1));
            const auto point=next+offset;const auto floor=world.sample(point.x,point.z);
            if(floor.valid&&floor.height-point.y>penetration){penetration=static_cast<float>(floor.height)-point.y;arm=offset;n=glm::vec3(floor.normal);}
        }
        if(penetration>0){
            next.y+=penetration;
            const auto inverseInertia=[&](glm::vec3 v){const auto h=p.half;
                const auto diagonal=glm::max(glm::vec3(h.y*h.y+h.z*h.z,h.x*h.x+h.z*h.z,h.x*h.x+h.y*h.y)/3.f,glm::vec3(.01f));
                return p.rotation*((glm::conjugate(p.rotation)*v)/diagonal);
            };
            const auto contact=p.velocity+glm::cross(p.spin,arm);const float vn=glm::dot(contact,n);
            const float effective=1+glm::dot(n,glm::cross(inverseInertia(glm::cross(arm,n)),arm));
            const float impulse=std::max(0.f,-vn*1.08f)/std::max(1.f,effective);
            p.velocity+=n*impulse;p.spin+=inverseInertia(glm::cross(arm,n*impulse));
            p.velocity*=std::exp(-2.8f*dt);p.spin*=std::exp(-2.5f*dt);
        }
        p.position=next;const float speed=glm::length(p.spin);
        if(speed>.001f)p.rotation=glm::normalize(glm::angleAxis(speed*dt,p.spin/speed)*p.rotation);
    }
    if(building_)for(auto& p:structure_){p.velocity.y-=9.81f*dt;auto next=p.position+p.velocity*dt;
        ObstacleHit hit;if(world.trace(p.position,next,p.radius,hit)){const auto n=glm::vec3(hit.normal);next=glm::vec3(hit.point)+n*.025f;p.velocity-=n*std::min(0.f,glm::dot(p.velocity,n))*1.15f;p.spin*=.6f;}
        const auto floor=world.sample(next.x,next.z);
        const float support=glm::dot(glm::abs(glm::vec3(glm::mat3_cast(p.rotation)[0][1],glm::mat3_cast(p.rotation)[1][1],glm::mat3_cast(p.rotation)[2][1])),p.half);
        if(next.y-support<floor.height){next.y=floor.height+support;if(p.velocity.y<0)p.velocity.y*= -.16f;p.velocity*=std::exp(-3*dt);p.spin*=std::exp(-3*dt);}
        p.position=next;const auto spin=glm::length(p.spin);if(spin>.001)p.rotation=glm::normalize(glm::angleAxis(spin*dt,p.spin/spin)*p.rotation);
    }
    if(!fragmented())for(int i=1;i<sections+shards;++i){parts_[i].position=parts_[0].position+parts_[0].rotation*(centre(std::min(i,sections-1),transport_)*scale_);parts_[i].rotation=parts_[0].rotation;}
}
namespace {
glm::vec2 crashVerticalBounds(const CrashSequence& crash,bool jet){
    float low=crash.impact().y;
    if(!crash.water()){
        for(const auto& p:crash.parts())low=std::min(low,p.position.y-p.radius);
        if(crash.building())for(const auto& p:crash.structure())low=std::min(low,p.position.y-p.radius);
    }
    const float size=(jet?1.f:.4f)*std::clamp(std::pow(crash.scale().x*crash.scale().z,.25f),1.f,1.45f);
    const float t=crash.age()-(crash.water()?3.2f:0),growth=std::min(std::max(0.f,t-.55f),17.f);
    const float plume=crash.severity()>.28f&&t>=0?std::max(t<12.f?48.f:0.f,12+growth*3.7f)*size:0;
    float high=crash.impact().y+plume;
    for(const auto& p:crash.parts())high=std::max(high,p.position.y+8.f*size);
    return {low,high};
}
}
glm::vec3 CrashSequence::focus()const{
    const auto bounds=crashVerticalBounds(*this,transport_);
    auto at=water_?glm::mix(impact_,parts_[0].position,.35f):building_?glm::mix(impact_,parts_[0].position,glm::smoothstep(2.f,10.f,age_)*.55f):parts_[0].position;
    at.y=(bounds.x+bounds.y)*.5f;
    if(building_)at+=normal_*(damageRadius_+3.f);
    return at;
}
glm::vec3 CrashSequence::cameraTarget()const{
    // Follow the main wreck, not the rising plume or the most distant shard.
    auto at=building_?glm::mix(impact_,parts_[0].position,.35f):parts_[0].position;
    if(building_)at+=normal_*(damageRadius_+3.f);
    if(water_)at.y=std::max(at.y,waterLevel_+.5f);
    return at;
}
float CrashSequence::viewRadius()const{
    const auto bounds=crashVerticalBounds(*this,transport_);
    float radius=(bounds.y-bounds.x)*1.2f+35.f;
    const auto at=focus();for(const auto& p:parts_)radius=std::max(radius,glm::length(p.position-at)*1.4f+25.f);
    return std::clamp(radius,transport_?130.f:50.f,650.f);
}
float CrashSequence::flash()const{const float t=age_-(water_?3.2f:0.f);return t>=0&&severity_>.3?severity_*std::exp(-t*4):0;}
void CrashSequence::sprites(std::vector<SmokeSprite>& out,bool detailed)const{
    if(!active_)return;
    const float explosionAge=age_-(water_?3.2f:0.f),size=(transport_?1.f:.4f)*std::clamp(std::pow(scale_.x*scale_.z,.25f),1.f,1.45f);
    const auto event=water_?waterOrigin():impact_;
    if(water_){
        // Entry and delayed fuel detonation launch separate spray impulses.
        for(int pulse=0;pulse<2;++pulse)for(int i=0;i<32;i+=detailed?1:2){const float delay=pulse*3.2f+(i%8)*.012f,t=age_-delay;if(t<0||t>2.8f||(pulse&&severity_<=.28f))continue;const float a=i*2.39996f,speed=6+noise(i*3)*13;
            SmokeSprite p;p.kind=5;p.position=(pulse?event:impact_)+glm::vec3(std::cos(a)*t*speed,(11+noise(i)*8)*t-4.9f*t*t,std::sin(a)*t*speed)*size;
            if(p.position.y<waterLevel_)continue;
            p.radius=(.035f+noise(i)*.10f)*size;p.opacity=.75f*(1-t/2.8f);p.streak=glm::vec3(std::cos(a)*speed,(11+noise(i)*8)-9.8f*t,std::sin(a)*speed)*.035f;p.tint={.8f,.9f,1};out.push_back(p);
        }
        for(int pulse=0;pulse<2;++pulse)for(int i=0;i<4;++i){const float t=age_-pulse*3.2f-i*.23f;if(t<=0||t>55||(pulse&&severity_<=.28f))continue;const auto at=pulse?event:impact_;SmokeSprite p;p.kind=6;p.position={at.x,waterLevel_+.14f,at.z};p.streak={0,1,0};p.radius=(2+t*(5+pulse*3+i*.4f))*size;p.opacity=(1-t/55)*.32f;p.tint={.65f,.83f,.88f};out.push_back(p);}
        for(int i=0;i<12&&age_>1&&age_<60;++i){const float t=std::fmod(age_+i*.19f,2.6f);SmokeSprite p;p.kind=4;p.position=event+glm::vec3((noise(i)-.5f)*12,0,(noise(i+9)-.5f)*15);p.position.y=waterLevel_+.10f+std::sin(t*2)*.05f;p.radius=(.05f+t*.12f)*size;p.opacity=.45f*(1-glm::smoothstep(35.f,60.f,age_));p.tint={.5f,.8f,.9f};out.push_back(p);}
        for(const auto& hit:waterDisturbances_){const float t=age_-hit.born;if(hit.born<0||t>42)continue;SmokeSprite ring;ring.kind=6;ring.position=hit.position+glm::vec3(0,.15f,0);ring.streak={0,1,0};ring.radius=(1+t*3.5f)*size;ring.opacity=.25f*hit.energy*(1-t/42);ring.tint={.65,.8,.88};out.push_back(ring);
            if(t<2)for(int i=0;i<6;i+=detailed?1:2){const float a=i*2.39996f;SmokeSprite drop;drop.kind=5;drop.position=hit.position+glm::vec3(std::cos(a)*t*4,(5*t-4.9f*t*t)*hit.energy,std::sin(a)*t*4);if(drop.position.y<waterLevel_)continue;drop.radius=.07f;drop.opacity=.6f*(1-t/2);drop.streak={0,.5,0};drop.tint={.8,.9,1};out.push_back(drop);}}
        for(int pulse=0;pulse<2;++pulse)for(int i=0;i<12;i+=detailed?1:2){const float t=age_-pulse*3.2f;if(t<0||t>3||(pulse&&severity_<=.28f))continue;const float a=i*2.39996f;
            SmokeSprite p;p.kind=13;p.position=(pulse?event:impact_)+glm::vec3(std::cos(a)*t*7,(1+std::sin(t*.9f)*5)*size,std::sin(a)*t*7)+wind_*t*.2f;p.radius=(.4f+t*1.5f)*size;p.opacity=.28f*(1-t/3);p.tint={.72f,.85f,.92f};out.push_back(p);}
        if(age_<95){SmokeSprite slick;slick.kind=12;slick.position={event.x,waterLevel_+.06f,event.z};slick.streak={0,1,0};slick.radius=(3+std::min(age_,20.f)*.9f)*size;slick.opacity=.42f*(1-glm::smoothstep(65.f,95.f,age_));slick.tint={.09f,.14f,.16f};out.push_back(slick);}
        // Leaked fuel burns at the surface even after the fuselage submerges.
        if(age_>1.4f&&age_<95&&severity_>.28f){const float burn=glm::smoothstep(1.4f,2.6f,age_)*(1-glm::smoothstep(65.f,95.f,age_));
            for(int i=0;i<8;i+=detailed?1:2){const float t=std::fmod(age_+i*.19f,1.4f),a=i*2.39996f;SmokeSprite p;p.kind=3;p.seed=700+i;p.animation=std::max(0.f,explosionAge);p.position=event+glm::vec3(std::cos(a)*(2+i*.4f)*size,.4f+t*2.3f,std::sin(a)*(2+i*.4f)*size)+wind_*t*.12f;p.radius=(1.2f-t*.35f)*size;p.opacity=burn*std::sin(t/1.4f*glm::pi<float>());p.emissive=4;out.push_back(p);}
        }
    }
    if(severity_<=.28f||explosionAge<0)return;
    const float fade=1-glm::smoothstep(water_?65.f:45.f,water_?110.f:65.f,explosionAge);
    if(fade<=0)return;
    // The two supplied sequences contain a fireball and a rising mushroom plume.
    // Only two soft quads carry the initial blast; all sustained fire is independent.
    const float plumeLife=water_?18.f:12.f,blastLife=water_?9.f:7.f;
    if(explosionAge<plumeLife){SmokeSprite p;p.kind=8;p.radius=28.5f*size;
        p.position=event+glm::vec3(0,p.radius*.67f,0)+wind_*explosionAge*.08f;
        p.animation=glm::clamp(explosionAge/plumeLife*31.f,0.f,31.f);p.opacity=(1-glm::smoothstep(plumeLife*.8f,plumeLife,explosionAge))*.94f;p.emissive=4.5f;out.push_back(p);}
    if(explosionAge<blastLife){SmokeSprite p;p.kind=7;p.radius=(14+severity_*10)*size;
        p.position=event+normal_*1.3f+glm::vec3(0,p.radius*.58f,0);p.animation=explosionAge/blastLife*31;
        p.opacity=(1-glm::smoothstep(blastLife*.72f,blastLife,explosionAge))*.9f;p.emissive=5.5f;out.push_back(p);}
    // A narrow buoyant stem feeds a wide toroidal cap. Each lobe curls outward
    // while rising; world-space centres give parallax instead of a single flat cloud.
    const float growth=std::max(0.f,explosionAge-.55f),height=(5+std::min(growth,17.f)*3.0f)*size;
    for(int i=0;i<24;i+=detailed?1:2){const float fraction=(i+.5f)/24,angle=i*2.399963f+growth*.13f;
        SmokeSprite p;p.kind=9;p.seed=i*1.73f;p.animation=explosionAge;
        const float r=(.7f+fraction*1.8f)*size;
        p.position=event+glm::vec3(std::cos(angle)*r,fraction*height,std::sin(angle)*r)+wind_*growth*.18f*fraction;
        p.radius=((water_?2.2f:1.6f)+fraction*3.4f+std::min(growth*.15f,2.f))*size;
        p.angle=p.seed*1.7f+growth*.07f;p.opacity=.75f*glm::smoothstep(0.f,1.f,growth)*fade;p.tint={.17f,.16f,.15f};p.emissive=(1-fraction)*.08f;out.push_back(p);
    }
    for(int i=0;i<36;i+=detailed?1:2){const float angle=i*2.399963f;const float curl=growth*.3f+noise(i)*2;
        const float capRadius=(3+std::min(growth,15.f)*1.1f)*size;
        SmokeSprite p;p.kind=9;p.seed=50+i*1.91f;p.animation=explosionAge;
        const float radial=i<20?1.f:std::sqrt(noise(i+300))*.85f;
        p.position=event+glm::vec3(std::cos(angle)*(capRadius*radial+std::sin(curl)*2*size),height+std::sqrt(std::max(0.f,1-radial*radial))*capRadius*.5f+std::cos(curl)*3*size,std::sin(angle)*(capRadius*radial+std::sin(curl)*2*size))+wind_*growth*.18f;
        p.radius=(3.5f+std::min(growth*.36f,5.5f)+noise(i)*1.8f)*size;
        p.angle=p.seed*1.7f+growth*.06f;p.opacity=.78f*glm::smoothstep(0.f,1.1f,growth)*fade;p.tint=glm::vec3(.20f,.19f,.18f)*(1+noise(i)*.3f);out.push_back(p);
    }
    // Expanding dust and scorched fragments move away from the impact, not up
    // the smoke column. Deterministic ages keep pauses and resets repeatable.
    if(!water_&&explosionAge<4.5f)for(int i=0;i<20;i+=detailed?1:2){const float a=i*2.399963f,t=explosionAge;
        SmokeSprite p;p.kind=9;p.seed=100+i*2.2f;p.animation=t;
        p.position=impact_+glm::vec3(std::cos(a)*t*(3+noise(i)*4),t*.4f,std::sin(a)*t*(3+noise(i)*4))*size;
        p.radius=(.6f+t*1.1f)*size;p.opacity=(1-t/4.5f)*.42f;p.tint=building_?glm::vec3(.48f,.45f,.4f):glm::vec3(.41f,.33f,.24f);out.push_back(p);}
    // Every major broken section carries its own fire and a short wind-blown
    // soot trail. Anchors rotate with the debris, including airborne wings,
    // engines and tail, rather than staying at the original ground impact.
    for(int part=0;part<sections;++part){const auto& wreck=parts_[part];
        if(water_&&wreck.position.y+1.f<waterLevel_)continue;
        const float footprint=part<3?2.8f:part==3||part==4?2.1f:1.f;
        const auto anchor=water_?glm::vec3(wreck.position.x,std::max(waterLevel_+.15f,wreck.position.y),wreck.position.z):wreck.position;
        for(int j=0;j<(water_?1:3);j+=detailed?1:2){const int i=part*3+j;const float life=1.15f+noise(i)*.8f,a=std::fmod(explosionAge+i*.137f,life),f=a/life;
            SmokeSprite p;p.kind=3;p.seed=20+i*2.1f;p.animation=explosionAge;
            const auto offset=wreck.rotation*glm::vec3((noise(i*4)-.5f)*footprint,0,(noise(i*4+1)-.5f)*footprint)*size;
            p.position=anchor+offset+glm::vec3(0,.4f+f*(part<3?4.5f:3.f),0)*size+wind_*f*.15f;
            p.radius=(.9f+noise(i+8)*.85f)*(1-f*.5f)*size;p.opacity=std::sin(glm::pi<float>()*f)*fade*glm::smoothstep(0.f,.16f,explosionAge);
            p.emissive=4.f+noise(i)*2.f;out.push_back(p);
        }
        for(int j=0;j<(detailed&&!water_?2:1);++j){const float t=std::fmod(explosionAge+part*.31f+j*.8f,2.6f);
            SmokeSprite p;p.kind=9;p.seed=300+part*3+j;p.animation=explosionAge;
            p.position=anchor-wreck.velocity*std::min(t,.6f)*.45f+wind_*t*.35f+glm::vec3(0,1+t*3,0)*size;
            if(water_)p.position.y=std::max(p.position.y,waterLevel_+.25f);
            p.radius=(1.1f+t*1.3f)*size;p.opacity=.50f*(1-t/2.6f)*fade;p.tint={.12f,.12f,.115f};out.push_back(p);
        }
        // Major sections have their own supplied blast/plume sequences, scaled
        // by the physical volume of the fragment. The burning trail remains.
        const float delay=.65f+part*.32f,t=explosionAge-delay;
        if(part>0&&t>0&&t<9.f){const float volume=8*wreck.half.x*wreck.half.y*wreck.half.z;
            const float r=std::clamp(std::cbrt(std::max(.01f,volume))*1.5f,1.4f,11.f)*(.7f+severity_*.3f);
            SmokeSprite p;p.kind=8;p.seed=500+part;p.position=anchor+glm::vec3(0,r*.7f,0)+wind_*t*.08f;p.radius=r;p.animation=t/9*31;p.opacity=.82f*(1-glm::smoothstep(7.f,9.f,t));p.emissive=4;out.push_back(p);
            if(t<4){p.kind=7;p.seed=520+part;p.position=anchor+glm::vec3(0,r*.25f,0);p.radius=r*.65f;p.animation=t/4*31;p.opacity=.78f*(1-glm::smoothstep(3.f,4.f,t));out.push_back(p);}
        }
    }
    // A bounded subset of small falling panels also trails burning fuel.
    for(int i=0;i<4;i+=detailed?1:2){const auto& wreck=parts_[sections+i*5];if(water_&&wreck.position.y<waterLevel_)continue;
        const float t=std::fmod(explosionAge+i*.27f,1.2f);SmokeSprite p;p.kind=3;p.seed=450+i;p.animation=explosionAge;
        p.position=wreck.position+glm::vec3(0,t*1.7f,0);p.radius=(.35f+t*.25f)*size;p.opacity=(1-t/1.2f)*fade;p.emissive=4;out.push_back(p);
    }
    // Building fires stay at the breach even after the aircraft sections fall.
    if(building_)for(int i=0;i<12;i+=detailed?1:2){SmokeSprite p;p.kind=3;p.seed=160+i*3.1f;p.animation=explosionAge;
        const float pulse=.8f+.2f*std::sin(explosionAge*(3+noise(i)*2)+i);
        p.position=buildingFlameAnchor(i)+glm::vec3(0,(1+noise(i)*1.8f)*size,0);
        p.radius=(.85f+noise(i)*1.1f)*size*pulse;p.opacity=.9f*fade*glm::smoothstep(0.f,.2f,explosionAge);p.emissive=5;out.push_back(p);
        if(i%2==0){p.kind=9;p.seed+=200;p.position+=glm::vec3(0,3+std::fmod(explosionAge+i*.3f,4.f)*2,0)+wind_*.5f;
            p.radius*=2.2f;p.tint={.17f,.16f,.15f};p.opacity*=.65f;p.emissive=.08f;out.push_back(p);}
    }
    if(explosionAge<6)for(int i=0;i<12;++i){const float t=explosionAge;SmokeSprite p;p.kind=3;p.seed=i;
        p.position=impact_+glm::vec3((noise(i*7)-.5f)*t*16,(5+noise(i)*11)*t-4.9f*t*t,(noise(i*7+1)-.5f)*t*16)*size;
        if(p.position.y<groundLevel_)continue;
        p.radius=.08f+noise(i)*.12f;p.opacity=(1-t/6)*.8f;p.emissive=8;p.animation=t;out.push_back(p);}
}
glm::vec3 CrashSequence::buildingFlameAnchor(int site)const{
    auto tangent=glm::cross(glm::vec3(0,1,0),normal_);if(glm::length(tangent)<.1f)tangent={1,0,0};else tangent=glm::normalize(tangent);
    const auto vertical=glm::normalize(glm::cross(normal_,tangent));const float angle=site*2.399963f;
    auto p=impact_+(tangent*std::cos(angle)+vertical*std::sin(angle))*damageRadius_*.72f;
    p=glm::clamp(p,structureCentre_-structureHalf_,structureCentre_+structureHalf_);return p+normal_*.8f;
}
float CrashSequence::fireStrength()const{
    if(water_&&active_&&severity_>.28f)return severity_*glm::smoothstep(1.4f,2.6f,age_)*(1-glm::smoothstep(65.f,95.f,age_))*(age_<3.2f?.22f:1.f);
    const float t=age_-(water_?3.2f:0);if(!active_||t<0||severity_<=.28f)return 0;
    return severity_*(1-glm::smoothstep(45.f,65.f,t))*(.86f+.08f*std::sin(t*13)+.06f*std::sin(t*23));
}
}
