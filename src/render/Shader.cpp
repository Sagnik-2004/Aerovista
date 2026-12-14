#include "render/Shader.hpp"
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>
#include <algorithm>

namespace av {
namespace {
GLuint compile(const std::filesystem::path& path,GLenum type) {
    std::ifstream in(path);
    if(!in) throw std::runtime_error("Cannot read shader: "+path.string());
    std::ostringstream stream;
    for (std::string line; std::getline(in,line);) {
        if (line.rfind("#include \"", 0) == 0 && line.back() == '"') {
            const auto includePath = path.parent_path() / line.substr(10,line.size()-11);
            std::ifstream included(includePath);
            if (!included) throw std::runtime_error("Cannot read shader include: "+includePath.string());
            stream << included.rdbuf() << '\n';
        } else stream << line << '\n';
    }
    const std::string text=stream.str(); const char* source=text.c_str();
    GLuint id=glCreateShader(type);glShaderSource(id,1,&source,nullptr);glCompileShader(id);
    GLint ok=0;glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
    if(!ok) {
        GLint size=0;glGetShaderiv(id,GL_INFO_LOG_LENGTH,&size);std::vector<char> info(static_cast<std::size_t>(std::max(size,1)));
        glGetShaderInfoLog(id,size,nullptr,info.data());glDeleteShader(id);
        throw std::runtime_error("Shader compilation failed: "+path.string()+"\n"+info.data());
    }
    return id;
}
}
Shader::Shader(const std::filesystem::path& v,const std::filesystem::path& f) {
    GLuint vs=compile(v,GL_VERTEX_SHADER),fs=0;
    try { fs=compile(f,GL_FRAGMENT_SHADER); }
    catch(...) { glDeleteShader(vs);throw; }
    program_=glCreateProgram();glAttachShader(program_,vs);glAttachShader(program_,fs);glLinkProgram(program_);
    glDeleteShader(vs);glDeleteShader(fs);
    GLint ok=0;glGetProgramiv(program_,GL_LINK_STATUS,&ok);
    if(!ok) {
        GLint size=0;glGetProgramiv(program_,GL_INFO_LOG_LENGTH,&size);std::vector<char> info(static_cast<std::size_t>(std::max(size,1)));
        glGetProgramInfoLog(program_,size,nullptr,info.data());glDeleteProgram(program_);program_=0;
        throw std::runtime_error(std::string("Shader link failed: ")+info.data());
    }
}
Shader::~Shader() { if(program_) glDeleteProgram(program_); }
GLint Shader::location(const char* name) {
    auto it=locations_.find(name);if(it!=locations_.end()) return it->second;
    const GLint loc=glGetUniformLocation(program_,name);
    if(loc<0) throw std::runtime_error(std::string("Missing shader uniform: ")+name);
    locations_.emplace(name,loc);return loc;
}
void Shader::set(const char* n,const glm::mat3& v){glUniformMatrix3fv(location(n),1,GL_FALSE,glm::value_ptr(v));}
void Shader::set(const char* n,const glm::mat4& v) { glUniformMatrix4fv(location(n),1,GL_FALSE,glm::value_ptr(v)); }
void Shader::set(const char* n,const glm::vec2& v){glUniform2fv(location(n),1,glm::value_ptr(v));}
void Shader::set(const char* n,const glm::vec3& v) { glUniform3fv(location(n),1,glm::value_ptr(v)); }
void Shader::set(const char* n,const glm::vec4& v){glUniform4fv(location(n),1,glm::value_ptr(v));}
void Shader::set(const char* n,float v) { glUniform1f(location(n),v); }
void Shader::set(const char* n,int v){glUniform1i(location(n),v);}
}
