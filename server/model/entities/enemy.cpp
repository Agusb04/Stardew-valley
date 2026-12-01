#include "server/model/entities/enemy.h"

#include <algorithm>
#include <cmath>
#include <random>

void Enemy::takeDamage(float damage) {
    if (isImmortal || isDead)
        return;

    currentHealth -= damage;
    if (currentHealth <= 0.0f) {
        currentHealth = 0.0f;
        isDead = true;
        onDeath();
    }
}

Position Enemy::stepTowards(Position target, float deltaTime) const {
    const float dx = target.x - position.x;
    const float dy = target.y - position.y;
    const float distance = std::sqrt(dx * dx + dy * dy);

    if (distance <= 0.001f) {
        return position;
    }

    const float step = movementSpeed * deltaTime;
    if (step >= distance) {
        return target;
    }

    return {position.x + (dx / distance) * step, position.y + (dy / distance) * step};
}

Position Enemy::patrolStep(float deltaTime) {
    constexpr float PATROL_RADIUS = 2.0F;
    constexpr float PATROL_SPEED_FACTOR = 0.5F;
    const float left = patrolOrigin.x - PATROL_RADIUS;
    const float right = patrolOrigin.x + PATROL_RADIUS;
    if (patrolRight && position.x >= right) {
        reversePatrol();
    } else if (!patrolRight && position.x <= left) {
        reversePatrol();
    }
    const Position target{patrolRight ? right : left, patrolOrigin.y};
    // Un paso corto evita saltar una celda bloqueada incluso con un tick largo.
    if (movementSpeed <= 0.0F || deltaTime <= 0.0F) {
        return position;
    }
    const float patrolTime = std::min(deltaTime * PATROL_SPEED_FACTOR, 0.5F / movementSpeed);
    return stepTowards(target, patrolTime);
}

uint32_t Enemy::calculateGoldDrop() const {
    if (!isDead)
        return 0;

    // Drop aleatorio de oro: cada muerte tira de nuevo (un esqueleto que revive no repite).
    static thread_local std::mt19937 gen{std::random_device{}()};
    std::uniform_int_distribution<uint32_t> dis(goldMin, goldMax);
    return dis(gen);
}
