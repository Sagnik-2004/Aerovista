#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <filesystem>
#include <unordered_map>
#include <string>

namespace av {
class Shader {
public:
    Shader(const std::filesystem::path& vertex,const std::filesystem::path& fragment);
    ~Shader();
    Shader(const Shader&)=delete;
    Shader& operator=(const Shader&)=delete;
    void use() const { glUseProgram(program_); }
    void set(const char* name,const glm::mat4& value);
    void set(const char* name,const glm::mat3& value);
    void set(const char* name,const glm::vec2& value);
    void set(const char* name,const glm::vec3& value);
    void set(const char* name,const glm::vec4& value);
    void set(const char* name,float value);
    void set(const char* name,int value);
private:
    GLint location(const char* name);
    GLuint program_=0;
    std::unordered_map<std::string,GLint> locations_;
};
}
