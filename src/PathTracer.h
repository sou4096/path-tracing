#pragma once

#include "Game.h"
#include "LinearMath.h"
#include "Shader.h"

#include <GL/glew.h>

#include <vector>

class PathTracer {
public:
    static constexpr int kWidth = 640;
    static constexpr int kHeight = 360;
    static constexpr size_t kMaxSpheres = 256;

    bool initialize();
    void shutdown();
    void captureScene(const Game& game);
    void render(int windowWidth, int windowHeight);
    bool moveCamera(unsigned char key);
    void resetAccumulation();
    unsigned int sampleCount() const { return sampleCount_; }
    size_t sphereCount() const { return spheres_.size(); }

private:
    struct alignas(16) SphereGPU {
        float positionRadius[4];
        float colorIntensity[4];
    };
    static_assert(sizeof(SphereGPU) == 32, "C++ and GLSL sphere layout must match");

    bool createAccumulationTextures();
    void display(int windowWidth, int windowHeight);

    ShaderProgram pathTraceProgram_;
    ShaderProgram displayProgram_;
    GLuint accumulationTextures_[2]{};
    GLuint sphereSsbo_ = 0;
    GLuint fullscreenVao_ = 0;
    std::vector<SphereGPU> spheres_;
    Vec3 playerPosition_{};
    float playerRadius_ = 0.34f;
    Vec3 cameraPosition_{0.0f, 7.8f, -10.5f};
    Vec3 cameraTarget_{0.0f, 0.4f, 6.5f};
    unsigned int sampleCount_ = 0;
    int currentTexture_ = 0;
    int enhancedLightCount_ = 0;
};
