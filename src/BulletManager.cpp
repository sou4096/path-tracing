#include "BulletManager.h"

#include <cmath>

void BulletManager::clear() {
    for (Bullet& bullet : bullets_) bullet.active = false;
    nextSlot_ = 0;
    activeCount_ = 0;
}

bool BulletManager::spawn(const Vec3& position, const Vec3& velocity, BulletType type) {
    for (size_t attempt = 0; attempt < kCapacity; ++attempt) {
        const size_t slot = (nextSlot_ + attempt) % kCapacity;
        if (!bullets_[slot].active) {
            Bullet& bullet = bullets_[slot];
            bullet.position = position;
            bullet.velocity = velocity;
            bullet.type = type;
            bullet.radius = type == BulletType::Enhanced ? 0.28f : 0.16f;
            bullet.active = true;
            nextSlot_ = (slot + 1) % kCapacity;
            ++activeCount_;
            return true;
        }
    }
    return false;
}

void BulletManager::update(float deltaTime) {
    for (Bullet& bullet : bullets_) {
        if (!bullet.active) continue;
        bullet.position += bullet.velocity * deltaTime;
        if (bullet.position.z < -8.0f || bullet.position.z > 27.0f || std::abs(bullet.position.x) > 11.0f) {
            bullet.active = false;
            --activeCount_;
        }
    }
}

int BulletManager::collide(const Vec3& position, float radius) {
    for (Bullet& bullet : bullets_) {
        if (!bullet.active) continue;
        const float dx = bullet.position.x - position.x;
        const float dz = bullet.position.z - position.z;
        const float combinedRadius = radius + bullet.radius;
        if (dx * dx + dz * dz <= combinedRadius * combinedRadius) {
            const int damage = bullet.type == BulletType::Enhanced ? 2 : 1;
            bullet.active = false;
            --activeCount_;
            return damage;
        }
    }
    return 0;
}

size_t BulletManager::enhancedCount() const {
    size_t count = 0;
    for (const Bullet& bullet : bullets_) if (bullet.active && bullet.type == BulletType::Enhanced) ++count;
    return count;
}
