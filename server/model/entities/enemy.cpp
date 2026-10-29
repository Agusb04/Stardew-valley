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

    float dx = target.x - position.x;
    float dy = target.y - position.y;
    float distance = std::sqrt(dx * dx + dy * dy);

    if (distance > 0.001f) {
        position.x += (dx / distance) * movementSpeed * deltaTime;
        position.y += (dy / distance) * movementSpeed * deltaTime;
    }
}

uint32_t Enemy::calculateGoldDrop() const {
    if (!isDead)
        return 0;

    // Drop aleatorio de oro, determinista por id de enemigo
    std::mt19937 gen(1337u + id);
    std::uniform_int_distribution<uint32_t> dis(goldMin, goldMax);
    return dis(gen);
}
