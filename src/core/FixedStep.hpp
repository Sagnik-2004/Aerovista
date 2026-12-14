#pragma once
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace av {
// Pure CPU accumulator: the renderer's frame rate never becomes a physics dt.
class FixedStep {
public:
    FixedStep(double hz, int maxSteps):dt_(1.0/hz),maxSteps_(maxSteps) {
        if(!std::isfinite(hz) || hz<=0 || !std::isfinite(dt_) || dt_<=0 || maxSteps<1) throw std::invalid_argument("Invalid fixed-step settings");
    }
    template<class F> int advance(double elapsed, F&& update) {
        if(!std::isfinite(elapsed) || elapsed<0) elapsed=0;
        const double clamped=std::min(elapsed,0.25);
        dropped_+=elapsed-clamped; accumulator_+=clamped;
        int steps=0;
        while(accumulator_+1e-12>=dt_ && steps<maxSteps_) {
            update(dt_); accumulator_-=dt_; ++steps; ++ticks_;
        }
        if(accumulator_>=dt_) { const double keep=std::fmod(accumulator_,dt_); dropped_+=accumulator_-keep; accumulator_=keep; }
        accumulator_=std::max(0.0,accumulator_);
        return steps;
    }
    void clear() { accumulator_=0; }
    double alpha() const { return accumulator_/dt_; }
    double dt() const { return dt_; }
    double droppedSeconds() const { return dropped_; }
    unsigned long long ticks() const { return ticks_; }
private:
    double dt_,accumulator_=0,dropped_=0; int maxSteps_; unsigned long long ticks_=0;
};
}
