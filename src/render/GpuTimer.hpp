#pragma once
#include <glad/gl.h>
#include <array>
namespace av {
// Query only completed GPU samples. Never wait for a result or flush the pipeline.
class GpuTimer {
public:
    ~GpuTimer(){if(ids_[0])glDeleteQueries(4,ids_.data());}
    void begin(bool enabled){
        active_=-1;if(!enabled)return;if(!ids_[0])glGenQueries(4,ids_.data());
        if(pending_[next_]){GLint ready=0;glGetQueryObjectiv(ids_[next_],GL_QUERY_RESULT_AVAILABLE,&ready);if(!ready)return;GLuint64 elapsed=0;glGetQueryObjectui64v(ids_[next_],GL_QUERY_RESULT,&elapsed);milliseconds_=elapsed*1e-6;pending_[next_]=false;}
        glBeginQuery(GL_TIME_ELAPSED,ids_[next_]);active_=next_;
    }
    void end(){if(active_<0)return;glEndQuery(GL_TIME_ELAPSED);pending_[active_]=true;next_=(active_+1)%4;active_=-1;}
    double milliseconds()const{return milliseconds_;}
private:std::array<GLuint,4> ids_{};std::array<bool,4> pending_{};int next_=0,active_=-1;double milliseconds_=-1;
};
}
