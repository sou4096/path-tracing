#include "RasterRenderer.h"

#include "LinearMath.h"

#include <array>
#include <iostream>
#include <string>

namespace {
std::string shaderPath(const char* fileName) { return std::string("shaders/") + fileName; }

struct StageVertex {
    float position[3];
    float normal[3];
    float uv[2];
};

void appendQuad(std::vector<StageVertex>& vertices,
                const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d,
                const Vec3& normal, float uScale, float vScale) {
    const std::array<Vec3, 6> positions{a, b, c, a, c, d};
    const std::array<std::array<float, 2>, 6> uv{{
        {{0.0f, 0.0f}}, {{uScale, 0.0f}}, {{uScale, vScale}},
        {{0.0f, 0.0f}}, {{uScale, vScale}}, {{0.0f, vScale}}
    }};
    for (size_t i = 0; i < positions.size(); ++i) {
        vertices.push_back({
            {positions[i].x, positions[i].y, positions[i].z},
            {normal.x, normal.y, normal.z},
            {uv[i][0], uv[i][1]}
        });
    }
}
}

bool RasterRenderer::initialize() {
    if (!stageProgram_.load({
            {GL_VERTEX_SHADER, shaderPath("game.vert")},
            {GL_FRAGMENT_SHADER, shaderPath("game.frag")}})) return false;
    if (!bulletProgram_.load({
            {GL_VERTEX_SHADER, shaderPath("bullet.vert")},
            {GL_FRAGMENT_SHADER, shaderPath("bullet.frag")}})) return false;
    if (!displayProgram_.load({
            {GL_VERTEX_SHADER, shaderPath("fullscreen.vert")},
            {GL_FRAGMENT_SHADER, shaderPath("display.frag")}})) return false;
    if (!laneTexture_.createProceduralLaneTexture()) return false;
    if (!createFramebuffer() || !createGeometry()) return false;
    instances_.reserve(BulletManager::kCapacity + 1);
    return true;
}

bool RasterRenderer::createFramebuffer() {
    glGenFramebuffers(1, &framebuffer_);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_);

    glGenTextures(1, &colorTexture_);
    glBindTexture(GL_TEXTURE_2D, colorTexture_);
    glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA16F, kWidth, kHeight);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colorTexture_, 0);

    glGenRenderbuffers(1, &depthBuffer_);
    glBindRenderbuffer(GL_RENDERBUFFER, depthBuffer_);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, kWidth, kHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthBuffer_);

    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "[OpenGL] Raster FBO is incomplete: 0x" << std::hex << status << std::dec << '\n';
        return false;
    }
    return true;
}

bool RasterRenderer::createGeometry() {
    std::vector<StageVertex> vertices;
    appendQuad(vertices, {-5.0f, 0.0f, -6.0f}, {5.0f, 0.0f, -6.0f}, {5.0f, 0.0f, 24.0f}, {-5.0f, 0.0f, 24.0f}, {0.0f, 1.0f, 0.0f}, 5.0f, 15.0f);
    appendQuad(vertices, {-5.0f, 0.0f, 24.0f}, {-5.0f, 0.0f, -6.0f}, {-5.0f, 3.0f, -6.0f}, {-5.0f, 3.0f, 24.0f}, {1.0f, 0.0f, 0.0f}, 15.0f, 2.0f);
    appendQuad(vertices, {5.0f, 0.0f, -6.0f}, {5.0f, 0.0f, 24.0f}, {5.0f, 3.0f, 24.0f}, {5.0f, 3.0f, -6.0f}, {-1.0f, 0.0f, 0.0f}, 15.0f, 2.0f);
    stageVertexCount_ = static_cast<GLsizei>(vertices.size());

    glGenVertexArrays(1, &stageVao_);
    glGenBuffers(1, &stageVbo_);
    glBindVertexArray(stageVao_);
    glBindBuffer(GL_ARRAY_BUFFER, stageVbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(StageVertex)), vertices.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(StageVertex), reinterpret_cast<void*>(offsetof(StageVertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(StageVertex), reinterpret_cast<void*>(offsetof(StageVertex, normal)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(StageVertex), reinterpret_cast<void*>(offsetof(StageVertex, uv)));

    glGenVertexArrays(1, &bulletVao_);
    glGenBuffers(1, &bulletVbo_);
    glBindVertexArray(bulletVao_);
    glBindBuffer(GL_ARRAY_BUFFER, bulletVbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>((BulletManager::kCapacity + 1) * sizeof(BulletInstance)), nullptr, GL_STREAM_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(BulletInstance), reinterpret_cast<void*>(offsetof(BulletInstance, positionRadius)));
    glVertexAttribDivisor(0, 1);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(BulletInstance), reinterpret_cast<void*>(offsetof(BulletInstance, colorIntensity)));
    glVertexAttribDivisor(1, 1);

    glGenVertexArrays(1, &fullscreenVao_);
    return stageVao_ && stageVbo_ && bulletVao_ && bulletVbo_ && fullscreenVao_;
}

void RasterRenderer::render(const Game& game, int windowWidth, int windowHeight) {
    renderScene(game);
    renderHud(game);
    displayToWindow(windowWidth, windowHeight);
}

void RasterRenderer::renderScene(const Game& game) {
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_);
    glViewport(0, 0, kWidth, kHeight);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glClearColor(0.002f, 0.004f, 0.016f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const Mat4 projection = perspective(55.0f * 3.14159265f / 180.0f, static_cast<float>(kWidth) / kHeight, 0.1f, 80.0f);
    const Mat4 view = lookAt({0.0f, 8.6f, -11.5f}, {0.0f, 0.0f, 7.0f}, {0.0f, 1.0f, 0.0f});
    const Mat4 viewProjection = projection * view;

    stageProgram_.use();
    glUniformMatrix4fv(stageProgram_.uniform("uViewProjection"), 1, GL_FALSE, viewProjection.m);
    glUniform1f(stageProgram_.uniform("uTime"), game.elapsedTime());
    laneTexture_.bind(0);
    glUniform1i(stageProgram_.uniform("uTexture"), 0);
    glBindVertexArray(stageVao_);
    glDrawArrays(GL_TRIANGLES, 0, stageVertexCount_);

    instances_.clear();
    for (const Bullet& bullet : game.bulletManager().bullets()) {
        if (!bullet.active) continue;
        const bool enhanced = bullet.type == BulletType::Enhanced;
        instances_.push_back({
            {bullet.position.x, bullet.position.y, bullet.position.z, bullet.radius},
            {enhanced ? 1.0f : 0.08f, enhanced ? 0.10f : 0.72f, enhanced ? 0.85f : 1.0f, enhanced ? 7.0f : 3.0f}
        });
    }
    const Player& player = game.player();
    const bool blink = player.invincibility > 0.0f && (static_cast<int>(player.invincibility * 16.0f) % 2 == 0);
    instances_.push_back({
        {player.position.x, player.position.y, player.position.z, player.visualRadius},
        {blink ? 1.0f : 0.4f, blink ? 0.15f : 0.95f, 1.0f, 6.0f}
    });

    glBindBuffer(GL_ARRAY_BUFFER, bulletVbo_);
    glBufferSubData(GL_ARRAY_BUFFER, 0, static_cast<GLsizeiptr>(instances_.size() * sizeof(BulletInstance)), instances_.data());
    bulletProgram_.use();
    glUniformMatrix4fv(bulletProgram_.uniform("uViewProjection"), 1, GL_FALSE, viewProjection.m);
    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    glBindVertexArray(bulletVao_);
    glDrawArraysInstanced(GL_POINTS, 0, 1, static_cast<GLsizei>(instances_.size()));
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void RasterRenderer::renderHud(const Game& game) {
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_SCISSOR_TEST);
    glScissor(18, kHeight - 32, 170, 14);
    glClearColor(0.015f, 0.02f, 0.06f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    const int hpWidth = static_cast<int>(160.0f * static_cast<float>(game.player().hp) / 3.0f);
    glScissor(23, kHeight - 29, hpWidth, 8);
    glClearColor(game.player().hp > 1 ? 0.05f : 0.8f, game.player().hp > 1 ? 0.85f : 0.08f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);
}

void RasterRenderer::displayToWindow(int windowWidth, int windowHeight) {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, windowWidth, windowHeight);
    glDisable(GL_DEPTH_TEST);
    glClearColor(0.001f, 0.002f, 0.008f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    displayProgram_.use();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, colorTexture_);
    glUniform1i(displayProgram_.uniform("uImage"), 0);
    glUniform2f(displayProgram_.uniform("uWindowSize"), static_cast<float>(windowWidth), static_cast<float>(windowHeight));
    glUniform2f(displayProgram_.uniform("uTexelSize"), 1.0f / kWidth, 1.0f / kHeight);
    glUniform1f(displayProgram_.uniform("uBloomStrength"), 0.24f);
    glBindVertexArray(fullscreenVao_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

void RasterRenderer::shutdown() {
    laneTexture_.reset();
    if (fullscreenVao_) glDeleteVertexArrays(1, &fullscreenVao_);
    if (bulletVbo_) glDeleteBuffers(1, &bulletVbo_);
    if (bulletVao_) glDeleteVertexArrays(1, &bulletVao_);
    if (stageVbo_) glDeleteBuffers(1, &stageVbo_);
    if (stageVao_) glDeleteVertexArrays(1, &stageVao_);
    if (depthBuffer_) glDeleteRenderbuffers(1, &depthBuffer_);
    if (colorTexture_) glDeleteTextures(1, &colorTexture_);
    if (framebuffer_) glDeleteFramebuffers(1, &framebuffer_);
    fullscreenVao_ = bulletVbo_ = bulletVao_ = stageVbo_ = stageVao_ = 0;
    depthBuffer_ = colorTexture_ = framebuffer_ = 0;
}
