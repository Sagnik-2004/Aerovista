#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <vector>
namespace av {
struct FrameSample {double total=0,events=0,simulation=0,shadows=0,world=0,present=0,gpu=-1;
    std::array<double,8> render{}; // sky/terrain, water, airport/scenery, vegetation, people, aircraft, transparency, cockpit/post
};
class FramePacing {
public:
    void observe(const FrameSample& s){
        samples_[count_%samples_.size()]=s.total;++count_;max_=std::max(max_,s.total);if(s.total>50)++hitches_;
        if(count_<30||count_%30==0){auto sorted=samples_;const auto n=static_cast<std::size_t>(std::min<std::uint64_t>(count_,samples_.size()));std::sort(sorted.begin(),sorted.begin()+n);
            p95_=sorted[static_cast<std::size_t>((n-1)*.95)];p99_=sorted[static_cast<std::size_t>((n-1)*.99)];}
    }
    double p95()const{return p95_;}double p99()const{return p99_;}double maximum()const{return max_;}
    std::uint64_t hitches()const{return hitches_;}
private:
    std::array<double,240> samples_{};std::uint64_t count_=0,hitches_=0;double p95_=0,p99_=0,max_=0;
};
}
