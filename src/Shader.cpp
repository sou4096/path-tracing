#include "Shader.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

ShaderProgram::~ShaderProgram() { reset(); }

ShaderProgram::ShaderProgram(ShaderProgram&& other) noexcept : program_(other.program_) {
    other.program_ = 0;
}

ShaderProgram& ShaderProgram::operator=(ShaderProgram&& other) noexcept {
    if (this != &other) {
        reset();
        program_ = other.program_;
        other.program_ = 0;
    }
    return *this;
}

bool ShaderProgram::readTextFile(const std::string& path, std::string& text) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        std::cerr << "[Shader] File not found: " << path << '\n';
        return false;
    }
    std::ostringstream stream;
    stream << file.rdbuf();
    text = stream.str();
    return true;
}

GLuint ShaderProgram::compileStage(GLenum type, const std::string& path) {
    std::string source;
    if (!readTextFile(path, source)) {
        return 0;
    }

    const char* sourcePointer = source.c_str();
    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &sourcePointer, nullptr);
    glCompileShader(shader);

    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    GLint logLength = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
    if (logLength > 1) {
        std::vector<char> log(static_cast<size_t>(logLength));
        glGetShaderInfoLog(shader, logLength, nullptr, log.data());
        std::cerr << "[Shader] Compile log (" << path << "):\n" << log.data() << '\n';
    }
    if (success != GL_TRUE) {
        std::cerr << "[Shader] Compilation failed: " << path << '\n';
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

bool ShaderProgram::load(std::initializer_list<std::pair<GLenum, std::string>> stages) {
    reset();
    std::vector<GLuint> shaders;
    for (const auto& stage : stages) {
        const GLuint shader = compileStage(stage.first, stage.second);
        if (!shader) {
            for (GLuint compiled : shaders) glDeleteShader(compiled);
            return false;
        }
        shaders.push_back(shader);
    }

    program_ = glCreateProgram();
    for (GLuint shader : shaders) glAttachShader(program_, shader);
    glLinkProgram(program_);
    for (GLuint shader : shaders) {
        glDetachShader(program_, shader);
        glDeleteShader(shader);
    }

    GLint success = GL_FALSE;
    glGetProgramiv(program_, GL_LINK_STATUS, &success);
    GLint logLength = 0;
    glGetProgramiv(program_, GL_INFO_LOG_LENGTH, &logLength);
    if (logLength > 1) {
        std::vector<char> log(static_cast<size_t>(logLength));
        glGetProgramInfoLog(program_, logLength, nullptr, log.data());
        std::cerr << "[Shader] Link log:\n" << log.data() << '\n';
    }
    if (success != GL_TRUE) {
        std::cerr << "[Shader] Program link failed.\n";
        reset();
        return false;
    }
    return true;
}

void ShaderProgram::reset() {
    if (program_) {
        glDeleteProgram(program_);
        program_ = 0;
    }
}

void ShaderProgram::use() const { glUseProgram(program_); }

GLint ShaderProgram::uniform(const char* name) const {
    const GLint location = glGetUniformLocation(program_, name);
    if (location < 0) std::cerr << "[Shader] Uniform not found: " << name << '\n';
    return location;
}
