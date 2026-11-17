#pragma once

#include <cstdint>

#include "common/config/game_config.h"
#include "common/constants/model/EnemyType.h"
#include "common/constants/model/Position.h"

class Enemy {
protected:
    static constexpr float ATTACK_COOLDOWN_SECONDS = 1.0f;

    uint16_t id;
    EnemyType type;

    Position position{0.0f, 0.0f};

    float maxHealth;
    float currentHealth;
    float attackDamage;
    float movementSpeed;
    uint32_t goldMin;
    uint32_t goldMax;

    bool isDead{false};
    bool isImmortal{false};
    float attackCooldown{0.0f};

public:
    Enemy(uint16_t id, EnemyType type, Position startPosition, const EnemyStatsConfig& statsConfig):
            id(id),
            type(type),
            position(startPosition),
            maxHealth(statsConfig.health),
            currentHealth(statsConfig.health),
            attackDamage(statsConfig.damage),
            movementSpeed(statsConfig.speed),
            goldMin(statsConfig.gold_min),
            goldMax(statsConfig.gold_max) {}
    virtual ~Enemy() = default;

    // Métodos polimórficos
    virtual void updateTick(float deltaTime) {
        attackCooldown -= deltaTime;
        if (attackCooldown < 0.0f) {
            attackCooldown = 0.0f;
        }
    }
    virtual void takeDamage(float damage);
    virtual void onDeath() {}

    // Loot y mecánicas específicas
    virtual uint32_t calculateGoldDrop() const;
    virtual bool shouldDropSilver() const { return false; }

    // Movimiento y combate
    void moveTowards(Position target, float deltaTime);
    bool canAttack() const { return attackCooldown <= 0.0f; }
    void resetAttackCooldown() { attackCooldown = ATTACK_COOLDOWN_SECONDS; }

    // Getters
    uint16_t getId() const { return id; }
    EnemyType getType() const { return type; }
    Position getPosition() const { return position; }
    float getAttackDamage() const { return attackDamage; }
    float getMovementSpeed() const { return movementSpeed; }
    float getCurrentHealth() const { return currentHealth; }
    float getMaxHealth() const { return maxHealth; }
    bool getIsDead() const { return isDead; }
    bool getIsImmortal() const { return isImmortal; }
};
