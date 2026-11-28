#pragma once

#include "server/model/entities/enemy.h"

class Vampire: public Enemy {
private:
    uint16_t partnerId{0};
    bool isInFrenzy{false};
    float baseAttackDamage;
    float baseMovementSpeed;
    static constexpr float BLOOD_REVIVE_DELAY_SECONDS = 3.0F;
    // Negativo indica que no hay sangre cerca; se reinicia al revivir.
    float bloodReviveTimer{-1.0F};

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

    // Si la pareja revivió, el frenesí termina y vuelven los valores de la config.
    void exitFrenzy() {
        if (!isInFrenzy)
            return;

        isInFrenzy = false;
        attackDamage = baseAttackDamage;
        movementSpeed = baseMovementSpeed;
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
        bloodReviveTimer = -1.0F;
        return true;
    }

    // Un jugador herido de gravedad o inconsciente cerca deja sangre: el vampiro
    // muerto empieza una cuenta regresiva para volver a la vida.
    void notifyBloodNearby() override {
        if (!isDead || bloodReviveTimer >= 0.0F)
            return;

        bloodReviveTimer = BLOOD_REVIVE_DELAY_SECONDS;
    }

    void updateTick(float deltaTime) override {
        Enemy::updateTick(deltaTime);
        if (bloodReviveTimer < 0.0F)
            return;

        bloodReviveTimer -= deltaTime;
        if (bloodReviveTimer <= 0.0F) {
            bloodReviveTimer = -1.0F;
            tryReviveFromBlood();
        }
    }

    std::optional<uint16_t> getPartnerId() const override { return partnerId; }
    bool getIsInFrenzy() const override { return isInFrenzy; }
    void setPartnerDead(bool partnerDead) override {
        if (partnerDead) {
            enterFrenzy();
        } else {
            exitFrenzy();
        }
    }
};
