#include "Texture.h"

#include <iostream>
#include <vector>

Texture2D::~Texture2D() { reset(); }

void Texture2D::reset() {
    if (id_) glDeleteTextures(1, &id_);
    id_ = 0;
}

bool Texture2D::createProceduralLaneTexture(int size) {
    std::vector<unsigned char> pixels(static_cast<size_t>(size * size * 4));
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const bool line = (x % 16 < 2) || (y % 16 < 2);
            const bool accent = (x + y) % 31 == 0;
            const size_t index = static_cast<size_t>((y * size + x) * 4);
            pixels[index + 0] = static_cast<unsigned char>(line ? 18 : 5);
            pixels[index + 1] = static_cast<unsigned char>(line ? 110 : 14);
            pixels[index + 2] = static_cast<unsigned char>(line ? 155 : (accent ? 90 : 28));
            pixels[index + 3] = 255;
        }
    }
    glGenTextures(1, &id_);
    glBindTexture(GL_TEXTURE_2D, id_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glGenerateMipmap(GL_TEXTURE_2D);
    if (!glIsTexture(id_)) {
        std::cerr << "[Texture] Procedural lane texture creation failed.\n";
        return false;
    }
    return true;
}

void Texture2D::bind(GLuint unit) const {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, id_);
}
