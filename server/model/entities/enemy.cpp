#include "server/model/entities/enemy.h"

#include <cmath>
#include <random>

Enemy::Enemy(uint16_t id, EnemyType type, float startX, float startY, uint16_t partnerId):
        id(id), type(type), posX(startX), posY(startY), partnerId(partnerId) {
    configureStatsByType();
}

void Enemy::configureStatsByType() {
    switch (type) {
        case EnemyType::SKELETON:
            maxHealth = 40.0f;
            attackDamage = 10.0f;
            movementSpeed = 30.0f;
            break;
        case EnemyType::ORC:
            maxHealth = 70.0f;
            attackDamage = 20.0f;
            movementSpeed = 35.0f;
            break;
        case EnemyType::VAMPIRE_MALE:
            maxHealth = 120.0f;
            attackDamage = 40.0f;
            movementSpeed = 45.0f;  // Golpea más fuerte
            break;
        case EnemyType::VAMPIRE_FEMALE:
            maxHealth = 100.0f;
            attackDamage = 25.0f;
            movementSpeed = 70.0f;  // Más rápida
            break;
        case EnemyType::SKULL_BLUE_FLAME:
            maxHealth = 1.0f;
            attackDamage = 15.0f;
            movementSpeed = 25.0f;
            isImmortal = true;
            break;
        case EnemyType::SKULL_GREEN_FLAME:
            maxHealth = 1.0f;
            attackDamage = 30.0f;
            movementSpeed = 12.5f;  // Doble daño, mitad velocidad
            isImmortal = true;
            break;
    }
    currentHealth = maxHealth;
}

void Enemy::takeDamage(float damage) {
    if (isImmortal || isDead)
        return;

    currentHealth -= damage;
    if (currentHealth <= 0.0f) {
        currentHealth = 0.0f;
        isDead = true;

        if (type == EnemyType::SKELETON) {
            respawnTimer = 10.0f;  // 10 segundos para revivir
        }
    }
}

void Enemy::enterFrenzy() {
    if (isInFrenzy || isDead)
        return;

    isInFrenzy = true;
    if (type == EnemyType::VAMPIRE_MALE) {
        attackDamage *= 2.0f;  // Duplica su fuerza
    } else if (type == EnemyType::VAMPIRE_FEMALE) {
        movementSpeed *= 2.0f;  // Duplica su velocidad
    }
}

void Enemy::updateTick(float deltaTime) {
    if (isDead && type == EnemyType::SKELETON) {
        respawnTimer -= deltaTime;
        if (respawnTimer <= 0.0f) {
            isDead = false;
            currentHealth = maxHealth;
        }
    }
}

bool Enemy::shouldDropSilver() const {
    if (type != EnemyType::ORC || !isDead)
        return false;

    // 20% probabilidad
    static std::mt19937 gen(1337);
    std::uniform_int_distribution<> dis(1, 100);
    return dis(gen) <= 20;
}