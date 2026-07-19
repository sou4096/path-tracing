#include "PathTracer.h"

#include <algorithm>
#include <array>
#include <iostream>
#include <string>

namespace {
std::string shaderPath(const char* fileName) { return std::string("shaders/") + fileName; }
}

bool PathTracer::initialize() {
    if (!pathTraceProgram_.load({{GL_COMPUTE_SHADER, shaderPath("pathtrace.comp")}})) return false;
    if (!displayProgram_.load({
            {GL_VERTEX_SHADER, shaderPath("fullscreen.vert")},
            {GL_FRAGMENT_SHADER, shaderPath("display.frag")}})) return false;
    if (!createAccumulationTextures()) return false;

    glGenBuffers(1, &sphereSsbo_);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, sphereSsbo_);
    glBufferData(GL_SHADER_STORAGE_BUFFER, static_cast<GLsizeiptr>(kMaxSpheres * sizeof(SphereGPU)), nullptr, GL_DYNAMIC_DRAW);
    if (!sphereSsbo_) {
        std::cerr << "[OpenGL] Path tracer SSBO creation failed.\n";
        return false;
    }
    glGenVertexArrays(1, &fullscreenVao_);
    return fullscreenVao_ != 0;
}

bool PathTracer::createAccumulationTextures() {
    glGenTextures(2, accumulationTextures_);
    for (GLuint texture : accumulationTextures_) {
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA32F, kWidth, kHeight);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        if (!glIsTexture(texture)) {
            std::cerr << "[OpenGL] Path tracer accumulation texture creation failed.\n";
            return false;
        }
    }
    return true;
}

void PathTracer::captureScene(const Game& game) {
    spheres_.clear();
    std::vector<SphereGPU> enhanced;
    std::vector<SphereGPU> normal;
    enhanced.reserve(kMaxSpheres);
    normal.reserve(kMaxSpheres);
    for (const Bullet& bullet : game.bulletManager().bullets()) {
        if (!bullet.active) continue;
        const bool isEnhanced = bullet.type == BulletType::Enhanced;
        SphereGPU sphere{
            {bullet.position.x, bullet.position.y, bullet.position.z, bullet.radius},
            {isEnhanced ? 1.0f : 0.04f, isEnhanced ? 0.08f : 0.65f, isEnhanced ? 0.75f : 1.0f, isEnhanced ? 8.0f : 2.2f}
        };
        (isEnhanced ? enhanced : normal).push_back(sphere);
    }

    const Vec3 camera = cameraPosition_;
    auto nearCamera = [&camera](const SphereGPU& a, const SphereGPU& b) {
        const Vec3 pa{a.positionRadius[0], a.positionRadius[1], a.positionRadius[2]};
        const Vec3 pb{b.positionRadius[0], b.positionRadius[1], b.positionRadius[2]};
        return dot(pa - camera, pa - camera) < dot(pb - camera, pb - camera);
    };
    std::sort(enhanced.begin(), enhanced.end(), nearCamera);
    std::sort(normal.begin(), normal.end(), nearCamera);
    enhancedLightCount_ = static_cast<int>(std::min(enhanced.size(), kMaxSpheres));
    for (const SphereGPU& sphere : enhanced) {
        if (spheres_.size() >= kMaxSpheres) break;
        spheres_.push_back(sphere);
    }
    for (const SphereGPU& sphere : normal) {
        if (spheres_.size() >= kMaxSpheres) break;
        spheres_.push_back(sphere);
    }

    glBindBuffer(GL_SHADER_STORAGE_BUFFER, sphereSsbo_);
    if (!spheres_.empty()) {
        glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, static_cast<GLsizeiptr>(spheres_.size() * sizeof(SphereGPU)), spheres_.data());
    }
    playerPosition_ = game.player().position;
    playerRadius_ = game.player().visualRadius;
    resetAccumulation();
    std::cout << "[Photo] Captured " << spheres_.size() << " bullets (" << enhancedLightCount_ << " enhanced lights).\n";
}

void PathTracer::render(int windowWidth, int windowHeight) {
    const int writeTexture = 1 - currentTexture_;
    pathTraceProgram_.use();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, accumulationTextures_[currentTexture_]);
    glUniform1i(pathTraceProgram_.uniform("uPrevious"), 0);
    glBindImageTexture(0, accumulationTextures_[writeTexture], 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, sphereSsbo_);
    glUniform1ui(pathTraceProgram_.uniform("uSampleIndex"), sampleCount_);
    glUniform1i(pathTraceProgram_.uniform("uSphereCount"), static_cast<GLint>(spheres_.size()));
    glUniform1i(pathTraceProgram_.uniform("uEnhancedLightCount"), enhancedLightCount_);
    glUniform3f(pathTraceProgram_.uniform("uPlayerPosition"), playerPosition_.x, playerPosition_.y, playerPosition_.z);
    glUniform1f(pathTraceProgram_.uniform("uPlayerRadius"), playerRadius_);
    glUniform3f(pathTraceProgram_.uniform("uCameraPosition"), cameraPosition_.x, cameraPosition_.y, cameraPosition_.z);
    glUniform3f(pathTraceProgram_.uniform("uCameraTarget"), cameraTarget_.x, cameraTarget_.y, cameraTarget_.z);
    glDispatchCompute((kWidth + 7) / 8, (kHeight + 7) / 8, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
    currentTexture_ = writeTexture;
    ++sampleCount_;
    display(windowWidth, windowHeight);
}

void PathTracer::display(int windowWidth, int windowHeight) {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, windowWidth, windowHeight);
    glDisable(GL_DEPTH_TEST);
    glClearColor(0.001f, 0.002f, 0.008f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    displayProgram_.use();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, accumulationTextures_[currentTexture_]);
    glUniform1i(displayProgram_.uniform("uImage"), 0);
    glUniform2f(displayProgram_.uniform("uWindowSize"), static_cast<float>(windowWidth), static_cast<float>(windowHeight));
    glUniform2f(displayProgram_.uniform("uTexelSize"), 1.0f / kWidth, 1.0f / kHeight);
    glUniform1f(displayProgram_.uniform("uBloomStrength"), 0.0f);
    glBindVertexArray(fullscreenVao_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

bool PathTracer::moveCamera(unsigned char key) {
    Vec3 movement;
    constexpr float step = 0.45f;
    switch (key) {
    case 'j': case 'J': movement.x = -step; break;
    case 'l': case 'L': movement.x = step; break;
    case 'i': case 'I': movement.z = step; break;
    case 'k': case 'K': movement.z = -step; break;
    case 'u': case 'U': movement.y = -step; break;
    case 'o': case 'O': movement.y = step; break;
    case 'c': case 'C':
        cameraPosition_ = {0.0f, 7.8f, -10.5f};
        cameraTarget_ = {0.0f, 0.4f, 6.5f};
        resetAccumulation();
        return true;
    default:
        return false;
    }
    cameraPosition_ += movement;
    cameraTarget_ += movement;
    resetAccumulation();
    return true;
}

void PathTracer::resetAccumulation() {
    sampleCount_ = 0;
    currentTexture_ = 0;
    static const std::vector<float> zeros(static_cast<size_t>(kWidth * kHeight * 4), 0.0f);
    for (GLuint texture : accumulationTextures_) {
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, kWidth, kHeight, GL_RGBA, GL_FLOAT, zeros.data());
    }
}

void PathTracer::shutdown() {
    if (fullscreenVao_) glDeleteVertexArrays(1, &fullscreenVao_);
    if (sphereSsbo_) glDeleteBuffers(1, &sphereSsbo_);
    if (accumulationTextures_[0] || accumulationTextures_[1]) glDeleteTextures(2, accumulationTextures_);
    fullscreenVao_ = sphereSsbo_ = 0;
    accumulationTextures_[0] = accumulationTextures_[1] = 0;
    pathTraceProgram_.reset();
    displayProgram_.reset();
}
