#pragma once

#include <cstdint>
#include <string>

enum class EnemyType : uint8_t {
    SKELETON,
    ORC,
    VAMPIRE_MALE,
    VAMPIRE_FEMALE,
    SKULL_BLUE_FLAME,
    SKULL_GREEN_FLAME
};

class Enemy {
private:
    uint16_t id;
    EnemyType type;

    float posX{0.0f};
    float posY{0.0f};

    float maxHealth{50.0f};
    float currentHealth{50.0f};
    float attackDamage{10.0f};
    float movementSpeed{40.0f};

    bool isDead{false};
    bool isImmortal{false};

    // Mecánicas de reaparición / Frenesí
    float respawnTimer{0.0f};  // Para Esqueletos y Vampiros
    bool isInFrenzy{false};    // Para Vampiros
    uint16_t partnerId{0};     // Vinculo entre la parejita de Vampiros

    void configureStatsByType();

public:
    Enemy(uint16_t id, EnemyType type, float startX, float startY, uint16_t partnerId = 0);

    // Actualización de estado (Llamado en cada tick)
    void updateTick(float deltaTime);

    void takeDamage(float damage);
    void enterFrenzy();         // Activa el buff x2 para Vampiro/Vampira
    bool tryReviveFromBlood();  // Trigger si un jugador es herido/muere cerca

    // Movimiento
    void moveTowards(float targetX, float targetY, float deltaTime);

    // Loot / Recompensas al morir
    uint32_t calculateGoldDrop() const;
    bool shouldDropSilver() const;  // 20% para Orcos

    // Getters
    uint16_t getId() const { return id; }
    EnemyType getType() const { return type; }
    float getPosX() const { return posX; }
    float getPosY() const { return posY; }
    float getAttackDamage() const { return attackDamage; }
    bool getIsDead() const { return isDead; }
    bool getIsImmortal() const { return isImmortal; }
    uint16_t getPartnerId() const { return partnerId; }
};