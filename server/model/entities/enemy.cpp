#include "server/model/entities/enemy.h"

#include <cmath>

Enemy::Enemy(uint16_t id, EnemyType type, Position startPosition):
        id(id), type(type), position(startPosition) {}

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

    // Drop aleatorio de oro según el tipo[cite: 8]
    static std::mt19937 gen(1337 + id);
    std::uniform_int_distribution<uint32_t> dis(5, 25);
    return dis(gen);
}