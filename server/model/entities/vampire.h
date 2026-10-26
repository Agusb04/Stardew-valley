#pragma once

#include "server/model/entities/enemy.h"

class Vampire: public Enemy {
private:
    uint16_t partnerId{0};
    bool isInFrenzy{false};
    float baseAttackDamage;
    float baseMovementSpeed;

public:
    Vampire(uint16_t id, EnemyType type, Position startPosition, uint16_t partnerId,
            const EnemyStatsConfig& statsConfig):
            Enemy(id, type, startPosition, statsConfig),
            partnerId(partnerId),
            baseAttackDamage(statsConfig.damage),
            baseMovementSpeed(statsConfig.speed) {}

    void enterFrenzy() {
        if (isInFrenzy || isDead)
            return;

        isInFrenzy = true;
        if (type == EnemyType::VAMPIRE_MALE) {
            attackDamage *= 2.0f;
        } else if (type == EnemyType::VAMPIRE_FEMALE) {
            movementSpeed *= 2.0f;
        }
    }

    bool tryReviveFromBlood() {
        if (!isDead)
            return false;

        isDead = false;
        currentHealth = maxHealth;

        // Al revivir se sale del frenesí y vuelven los valores de la config
        isInFrenzy = false;
        attackDamage = baseAttackDamage;
        movementSpeed = baseMovementSpeed;
        return true;
    }

    uint16_t getPartnerId() const { return partnerId; }
    bool getIsInFrenzy() const { return isInFrenzy; }
};
