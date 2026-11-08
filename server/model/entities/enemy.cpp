#include "server/model/entities/enemy.h"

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

void Enemy::moveTowards(Position target, float deltaTime) {
    if (isDead)
        return;

    const float dx = target.x - position.x;
    const float dy = target.y - position.y;
    const float distance = std::sqrt(dx * dx + dy * dy);

    if (distance <= 0.001f) {
        return;
    }

    const float step = movementSpeed * deltaTime;
    if (step >= distance) {
        position = target;
        return;
    }

    position.x += (dx / distance) * step;
    position.y += (dy / distance) * step;
}

uint32_t Enemy::calculateGoldDrop() const {
    if (!isDead)
        return 0;

    // Drop aleatorio de oro, determinista por id de enemigo
    std::mt19937 gen(1337u + id);
    std::uniform_int_distribution<uint32_t> dis(goldMin, goldMax);
    return dis(gen);
}
