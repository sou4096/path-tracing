#pragma once

#include <GL/glew.h>

class Texture2D {
public:
    ~Texture2D();
    bool createProceduralLaneTexture(int size = 64);
    void reset();
    void bind(GLuint unit) const;
    GLuint id() const { return id_; }

private:
    GLuint id_ = 0;
};
