#pragma once

#include "server/model/entities/enemy.h"

class Vampire: public Enemy {
private:
    uint16_t partnerId{0};
    bool isInFrenzy{false};

public:
    Vampire(uint16_t id, EnemyType type, Position startPosition, uint16_t partnerId):
            Enemy(id, type, startPosition), partnerId(partnerId) {
        if (type == EnemyType::VAMPIRE_MALE) {
            maxHealth = 120.0f;
            attackDamage = 40.0f;
            movementSpeed = 45.0f;
        } else {  // VAMPIRE_FEMALE
            maxHealth = 100.0f;
            attackDamage = 25.0f;
            movementSpeed = 70.0f;
        }
        currentHealth = maxHealth;
    }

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
        return true;
    }

    uint16_t getPartnerId() const { return partnerId; }
    bool getIsInFrenzy() const { return isInFrenzy; }
};