#pragma once

#include "BulletManager.h"

#include <array>
#include <vector>

struct SpawnEvent {
    float time;
    int patternType;
    float positionX;
    float positionZ;
    float angle;
    int bulletCount;
    int bulletType;
};

struct Player {
    Vec3 position{0.0f, 0.34f, -2.5f};
    float visualRadius = 0.34f;
    float hitRadius = 0.10f;
    int hp = 3;
    float invincibility = 0.0f;
};

class Game {
public:
    enum class State { Playing, Paused, GameOver };

    Game();
    void restart();
    void update(float deltaTime);
    void setKey(unsigned char key, bool pressed);
    void setSpecialKey(int key, bool pressed);
    void setPrecisionMode(bool enabled) { precisionMode_ = enabled; }
    void togglePause();
    void setPaused(bool paused);

    const Player& player() const { return player_; }
    const BulletManager& bulletManager() const { return bullets_; }
    State state() const { return state_; }
    int loopCount() const { return loopCount_; }
    float score() const { return score_; }
    float elapsedTime() const { return elapsedTime_; }
    float bulletSpeedMultiplier() const { return 1.0f + static_cast<float>(loopCount_) * 0.08f; }
    float spawnRateMultiplier() const { return 1.0f + static_cast<float>(loopCount_) * 0.05f; }

private:
    void buildChart();
    void spawnPattern(const SpawnEvent& event);
    void spawnWall(float z, int gapIndex, bool enhancedEdge);
    void spawnFan(const Vec3& origin, int count, float spread, bool enhancedCenter);

    Player player_;
    BulletManager bullets_;
    std::vector<SpawnEvent> chart_;
    std::array<bool, 256> keys_{};
    std::array<bool, 256> specialKeys_{};
    State state_ = State::Playing;
    bool precisionMode_ = false;
    float loopTime_ = 0.0f;
    float elapsedTime_ = 0.0f;
    float score_ = 0.0f;
    int loopCount_ = 0;
    size_t nextEvent_ = 0;
};
