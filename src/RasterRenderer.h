#pragma once

#include "Game.h"
#include "Shader.h"
#include "Texture.h"

#include <GL/glew.h>

#include <vector>

class RasterRenderer {
public:
    static constexpr int kWidth = 640;
    static constexpr int kHeight = 360;

    bool initialize();
    void shutdown();
    void render(const Game& game, int windowWidth, int windowHeight);
    GLuint colorTexture() const { return colorTexture_; }

private:
    struct BulletInstance {
        float positionRadius[4];
        float colorIntensity[4];
    };
    static_assert(sizeof(BulletInstance) == 32, "GPU instance layout must remain vec4 aligned");

    bool createFramebuffer();
    bool createGeometry();
    void renderScene(const Game& game);
    void renderHud(const Game& game);
    void displayToWindow(int windowWidth, int windowHeight);

    ShaderProgram stageProgram_;
    ShaderProgram bulletProgram_;
    ShaderProgram displayProgram_;
    Texture2D laneTexture_;
    GLuint framebuffer_ = 0;
    GLuint colorTexture_ = 0;
    GLuint depthBuffer_ = 0;
    GLuint stageVao_ = 0;
    GLuint stageVbo_ = 0;
    GLsizei stageVertexCount_ = 0;
    GLuint bulletVao_ = 0;
    GLuint bulletVbo_ = 0;
    GLuint fullscreenVao_ = 0;
    std::vector<BulletInstance> instances_;
};
