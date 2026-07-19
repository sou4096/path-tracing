#pragma once

#include "LinearMath.h"

#include <array>
#include <cstddef>

enum class BulletType : int { Normal = 0, Enhanced = 1 };

struct Bullet {
    Vec3 position;
    Vec3 velocity;
    float radius = 0.16f;
    BulletType type = BulletType::Normal;
    bool active = false;
};

class BulletManager {
public:
    static constexpr size_t kCapacity = 2000;

    void clear();
    bool spawn(const Vec3& position, const Vec3& velocity, BulletType type);
    void update(float deltaTime);
    int collide(const Vec3& position, float radius);
    size_t activeCount() const { return activeCount_; }
    size_t enhancedCount() const;
    const std::array<Bullet, kCapacity>& bullets() const { return bullets_; }

private:
    std::array<Bullet, kCapacity> bullets_{};
    size_t nextSlot_ = 0;
    size_t activeCount_ = 0;
};
