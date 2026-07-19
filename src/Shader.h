#pragma once

#include <GL/glew.h>

#include <initializer_list>
#include <string>
#include <utility>

class ShaderProgram {
public:
    ShaderProgram() = default;
    ~ShaderProgram();

    ShaderProgram(const ShaderProgram&) = delete;
    ShaderProgram& operator=(const ShaderProgram&) = delete;
    ShaderProgram(ShaderProgram&& other) noexcept;
    ShaderProgram& operator=(ShaderProgram&& other) noexcept;

    bool load(std::initializer_list<std::pair<GLenum, std::string>> stages);
    void reset();
    void use() const;
    GLuint id() const { return program_; }
    GLint uniform(const char* name) const;

private:
    static bool readTextFile(const std::string& path, std::string& text);
    static GLuint compileStage(GLenum type, const std::string& path);

    GLuint program_ = 0;
};
