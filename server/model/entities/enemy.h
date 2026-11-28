#pragma once

#include <cstdint>
#include <optional>

#include "common/config/game_config.h"
#include "common/constants/model/EnemyType.h"
#include "common/constants/model/Position.h"

class Enemy {
protected:
    static constexpr float ATTACK_COOLDOWN_SECONDS = 1.0f;

    uint16_t id;
    EnemyType type;

    Position position{0.0f, 0.0f};
    Position patrolOrigin;
    bool patrolRight{true};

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
            patrolOrigin(startPosition),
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

    // Mecánicas de los vampiros (la pareja y el frenesí). El resto de los enemigos no las tiene y
    // usa estos valores por defecto, así nadie necesita saber de qué clase concreta es un enemigo.
    virtual std::optional<uint16_t> getPartnerId() const { return std::nullopt; }
    virtual bool getIsInFrenzy() const { return false; }
    // El frenesí dura mientras la pareja siga muerta: si revive, el que quedó vivo se calma.
    virtual void setPartnerDead(bool) {}
    // Un jugador herido de gravedad o inconsciente cerca deja sangre.
    virtual void notifyBloodNearby() {}

    // Loot y mecánicas específicas
    virtual uint32_t calculateGoldDrop() const;
    virtual bool shouldDropSilver() const { return false; }

    // Movimiento y combate
    // Devuelve la posición candidata: el mundo decide si es caminable antes de aplicarla.
    Position stepTowards(Position target, float deltaTime) const;
    void setPosition(Position newPosition) { position = newPosition; }
    void resetPatrolOrigin() { patrolOrigin = position; }
    Position patrolStep(float deltaTime);
    void reversePatrol() { patrolRight = !patrolRight; }
    bool canAttack() const { return attackCooldown <= 0.0f; }
    // Ventana corta justo después del golpe: el snapshot la usa para dibujar la animación de
    // ataque.
    bool isAttacking() const { return attackCooldown > ATTACK_COOLDOWN_SECONDS - 0.25f; }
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
