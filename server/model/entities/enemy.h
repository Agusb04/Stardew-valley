#pragma once

#include <cstdint>
#include <random>

#include "common/constants/model/EnemyType.h"
#include "common/constants/model/Position.h"

class Enemy {
protected:
    uint16_t id;
    EnemyType type;

    Position position{0.0f, 0.0f};

    float maxHealth{50.0f};
    float currentHealth{50.0f};
    float attackDamage{10.0f};
    float movementSpeed{40.0f};

    bool isDead{false};
    bool isImmortal{false};

public:
    Enemy(uint16_t id, EnemyType type, Position startPosition);
    virtual ~Enemy() = default;

    // Métodos polimórficos
    virtual void updateTick(float deltaTime) {}
    virtual void takeDamage(float damage);
    virtual void onDeath() {}

    // Loot y mecánicas específicas
    virtual uint32_t calculateGoldDrop() const;
    virtual bool shouldDropSilver() const { return false; }  // Sobreescrito por Orc[cite: 8]

    // Movimiento
    void moveTowards(Position target, float deltaTime);

    // Getters
    uint16_t getId() const { return id; }
    EnemyType getType() const { return type; }
    Position getPosition() const { return position; }
    float getAttackDamage() const { return attackDamage; }
    float getCurrentHealth() const { return currentHealth; }
    float getMaxHealth() const { return maxHealth; }
    bool getIsDead() const { return isDead; }
    bool getIsImmortal() const { return isImmortal; }
};