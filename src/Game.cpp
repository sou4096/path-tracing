#include "Game.h"

#include <GL/freeglut.h>

#include <algorithm>
#include <cmath>

namespace {
constexpr float kPi = 3.14159265358979323846f;
constexpr float kLoopDuration = 30.0f;
}

Game::Game() { restart(); }

void Game::restart() {
    player_ = Player{};
    bullets_.clear();
    loopTime_ = 0.0f;
    elapsedTime_ = 0.0f;
    score_ = 0.0f;
    loopCount_ = 0;
    nextEvent_ = 0;
    state_ = State::Playing;
    buildChart();
}

void Game::buildChart() {
    chart_ = {
        {1.0f, 0, 0.0f, 19.0f, 0.0f, 7, 0},
        {3.5f, 0, 0.0f, 19.0f, 0.0f, 8, 0},
        {6.0f, 1, 0.0f, 19.0f, 0.0f, 11, 0},
        {8.5f, 1, 0.0f, 19.0f, 0.0f, 11, 1},
        {11.0f, 2, 0.0f, 10.0f, 0.0f, 12, 0},
        {14.0f, 3, 0.0f, 18.0f, 0.0f, 13, 0},
        {17.0f, 4, 0.0f, 18.0f, 0.0f, 5, 1},
        {20.0f, 3, -2.0f, 18.0f, 0.0f, 15, 0},
        {23.0f, 5, 0.0f, 19.0f, 0.0f, 18, 1},
        {26.0f, 5, 0.0f, 19.0f, 0.0f, 22, 1}
    };
}

void Game::update(float deltaTime) {
    if (state_ != State::Playing) return;

    const float moveSpeed = precisionMode_ ? 2.1f : 4.4f;
    Vec3 direction;
    // The fixed camera looks toward +Z, so screen-left corresponds to world +X.
    // Map controls in screen space to keep left/right movement intuitive.
    if (keys_['a'] || keys_['A'] || specialKeys_[GLUT_KEY_LEFT]) direction.x += 1.0f;
    if (keys_['d'] || keys_['D'] || specialKeys_[GLUT_KEY_RIGHT]) direction.x -= 1.0f;
    if (keys_['w'] || keys_['W'] || specialKeys_[GLUT_KEY_UP]) direction.z += 1.0f;
    if (keys_['s'] || keys_['S'] || specialKeys_[GLUT_KEY_DOWN]) direction.z -= 1.0f;
    if (length(direction) > 0.0f) player_.position += normalize(direction) * (moveSpeed * deltaTime);
    player_.position.x = std::clamp(player_.position.x, -4.35f, 4.35f);
    player_.position.z = std::clamp(player_.position.z, -4.7f, 6.5f);

    loopTime_ += deltaTime;
    elapsedTime_ += deltaTime;
    score_ += deltaTime * 100.0f * (1.0f + static_cast<float>(loopCount_) * 0.2f);
    player_.invincibility = std::max(0.0f, player_.invincibility - deltaTime);

    while (nextEvent_ < chart_.size() && chart_[nextEvent_].time <= loopTime_) {
        spawnPattern(chart_[nextEvent_]);
        ++nextEvent_;
    }
    if (loopTime_ >= kLoopDuration) {
        loopTime_ -= kLoopDuration;
        ++loopCount_;
        nextEvent_ = 0;
        if (loopCount_ % 3 == 0) player_.hp = std::min(3, player_.hp + 1);
    }

    bullets_.update(deltaTime);
    if (player_.invincibility <= 0.0f) {
        const int damage = bullets_.collide(player_.position, player_.hitRadius);
        if (damage > 0) {
            player_.hp = std::max(0, player_.hp - damage);
            player_.invincibility = 0.8f;
            if (player_.hp == 0) state_ = State::GameOver;
        }
    }
}

void Game::spawnPattern(const SpawnEvent& event) {
    const float speed = 3.1f * bulletSpeedMultiplier();
    const int bonus = std::min(loopCount_, 8);
    const BulletType eventType = event.bulletType ? BulletType::Enhanced : BulletType::Normal;
    switch (event.patternType) {
    case 0: {
        const int count = event.bulletCount + bonus / 2;
        for (int i = 0; i < count; ++i) {
            const float x = -4.0f + 8.0f * static_cast<float>(i) / static_cast<float>(std::max(1, count - 1));
            bullets_.spawn({x, 0.34f, event.positionZ}, {0.0f, 0.0f, -speed}, (i == count / 2 && eventType == BulletType::Enhanced) ? eventType : BulletType::Normal);
        }
        break;
    }
    case 1:
        spawnWall(event.positionZ, (loopCount_ * 3 + static_cast<int>(event.time)) % 8 + 1, eventType == BulletType::Enhanced);
        break;
    case 2:
        for (int i = 0; i < event.bulletCount + bonus; ++i) {
            const float z = 3.0f + static_cast<float>(i) * 1.15f;
            bullets_.spawn({-5.0f, 0.34f, z}, {speed * 0.72f, 0.0f, -speed * 0.35f}, BulletType::Normal);
            bullets_.spawn({5.0f, 0.34f, z + 0.55f}, {-speed * 0.72f, 0.0f, -speed * 0.35f}, i % 6 == 0 ? BulletType::Enhanced : BulletType::Normal);
        }
        break;
    case 3:
        spawnFan({event.positionX, 0.34f, event.positionZ}, event.bulletCount + bonus, 1.55f, false);
        break;
    case 4: {
        for (int i = 0; i < event.bulletCount + bonus / 2; ++i) {
            const Vec3 origin{-3.2f + static_cast<float>(i) * 6.4f / static_cast<float>(std::max(1, event.bulletCount - 1)), 0.34f, event.positionZ + i * 0.25f};
            const Vec3 direction = normalize(Vec3{player_.position.x - origin.x, 0.0f, player_.position.z - origin.z});
            bullets_.spawn(origin, direction * speed, i == event.bulletCount / 2 ? BulletType::Enhanced : BulletType::Normal);
        }
        break;
    }
    case 5:
        spawnWall(event.positionZ, (loopCount_ + static_cast<int>(event.time)) % 7 + 2, true);
        spawnFan({0.0f, 0.34f, event.positionZ + 1.0f}, event.bulletCount + bonus, 1.9f, true);
        break;
    default:
        break;
    }
}

void Game::spawnWall(float z, int gapIndex, bool enhancedEdge) {
    const float speed = 2.8f * bulletSpeedMultiplier();
    constexpr int count = 11;
    for (int i = 0; i < count; ++i) {
        if (std::abs(i - gapIndex) <= 1) continue;
        const float x = -4.5f + 9.0f * static_cast<float>(i) / static_cast<float>(count - 1);
        const bool edge = enhancedEdge && (std::abs(i - gapIndex) == 2);
        bullets_.spawn({x, 0.34f, z}, {0.0f, 0.0f, -speed}, edge ? BulletType::Enhanced : BulletType::Normal);
    }
}

void Game::spawnFan(const Vec3& origin, int count, float spread, bool enhancedCenter) {
    const float speed = 3.0f * bulletSpeedMultiplier();
    for (int i = 0; i < count; ++i) {
        const float fraction = count > 1 ? static_cast<float>(i) / static_cast<float>(count - 1) : 0.5f;
        const float angle = (fraction - 0.5f) * spread;
        const Vec3 direction{std::sin(angle), 0.0f, -std::cos(angle)};
        const bool enhanced = enhancedCenter && std::abs(i - count / 2) <= 1;
        bullets_.spawn(origin, direction * speed, enhanced ? BulletType::Enhanced : BulletType::Normal);
    }
}

void Game::setKey(unsigned char key, bool pressed) { keys_[key] = pressed; }

void Game::setSpecialKey(int key, bool pressed) {
    if (key >= 0 && key < static_cast<int>(specialKeys_.size())) specialKeys_[static_cast<size_t>(key)] = pressed;
}

void Game::togglePause() {
    if (state_ == State::Playing) state_ = State::Paused;
    else if (state_ == State::Paused) state_ = State::Playing;
}

void Game::setPaused(bool paused) {
    if (state_ == State::GameOver) return;
    state_ = paused ? State::Paused : State::Playing;
}
