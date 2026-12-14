#pragma once
#include <algorithm>
#include <cmath>
namespace av {
// Slow upward recovery and faster downward correction prevent resolution
// oscillation. Targets change in steps, never reallocating an FBO every frame.
class AdaptiveQuality {
public:
    void reset(bool software,float scale){software_=software;scale_=std::clamp(scale,.5f,1.f);average_=0;elapsed_=0;cooldown_=0;frames_=0;}
    float update(double milliseconds,double dt){
        if(!std::isfinite(milliseconds)||!std::isfinite(dt)||milliseconds<=0||dt<=0)return scale_;
        dt=std::min(dt,.25);elapsed_+=dt;cooldown_=std::max(0.,cooldown_-dt);++frames_;
        const double value=std::min(milliseconds,250.); // Do not chase capture/driver outliers.
        average_=average_==0?value:average_+(value-average_)*(1-std::exp(-dt/1.0));
        if(frames_<20||elapsed_<1.5||cooldown_>0)return scale_;
        const double target=software_?50.:18.5;
        const float minimum=software_?.5f:.65f;
        if(average_>target*1.18&&scale_>minimum){scale_=std::max(minimum,scale_-.05f);cooldown_=1.5;}
        else if(average_<target*.78&&scale_<1){scale_=std::min(1.f,scale_+.05f);cooldown_=4;}
        return scale_;
    }
    double averageMilliseconds()const{return average_;}
private:
    bool software_=false;float scale_=1;double average_=0,elapsed_=0,cooldown_=0;unsigned frames_=0;
};
}
