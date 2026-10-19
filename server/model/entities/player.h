#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "server/model/entities/inventory.h"

enum class PlayerState : uint8_t {
    NORMAL,
    WEAKENED,    // Vida <= 20% (Efectividad reducida al 50%)
    TIRED,       // Energía <= 10% (Velocidad reducida al 50%)
    UNCONSCIOUS  // Vida == 0 o Energía == 0 (Cae inconsciente, finaliza jornada)
};

class Player {
private:
    uint16_t id;
    std::string name;

    // Posición en el mapa
    float posX{0.0f};
    float posY{0.0f};

    // Atributos vitales
    float maxHealth{100.0f};
    float currentHealth{100.0f};

    float maxEnergy{100.0f};
    float currentEnergy{100.0f};

    // Dinero
    uint32_t goldenCoins{0};

    // Estado del ciclo diario
    bool isUnconscious{false};
    bool readyForNextDay{false};

    Inventory inventory;

    void updateStates();

public:
    Player(uint16_t id, std::string name, float startingPosX, float startingPosY,
           uint32_t startingGoldenCoins);

    // Movimiento
    void move(float dx, float dy, float deltaTime);
    float getSpeedMultiplier() const;

    // Modificadores de eficacia de combate/herramientas (Enunciado: Vida <= 20% -> 50% efectividad)
    float getEffectivenessMultiplier() const;

    // Gestión de vida y energía
    void consumeEnergy(float amount);
    void takeDamage(float amount);
    void heal(float amount);
    void restoreEnergy(float amount);

    // Transición de día
    void startNewDay(bool sleptInBed);
    void setReadyForNextDay(bool ready);
    bool isReadyForNextDay() const;

    // Delegación de gestión de Inventario
    bool addItem(const Item& item, uint8_t quantity = 1);
    bool removeItem(uint8_t slotIndex, uint8_t quantity = 1);
    std::optional<ItemStack> getInventorySlot(uint8_t slotIndex) const;
    bool isHoldingTool(uint8_t slotIndex) const;

    // Getters y Setters
    uint16_t getId() const { return id; }
    const std::string& getName() const { return name; }
    float getPosX() const { return posX; }
    float getPosY() const { return posY; }
    float getHealth() const { return currentHealth; }
    float getEnergy() const { return currentEnergy; }
    float getMaxHealth() const { return maxHealth; }
    float getMaxEnergy() const { return maxEnergy; }
    uint32_t getGoldenCoins() const { return goldenCoins; }
    bool getIsUnconscious() const { return isUnconscious; }

    // Economía
    void addGoldenCoins(uint32_t amount) { goldenCoins += amount; }
    bool deductGoldenCoins(uint32_t amount);

    // Cheats
    void setHealth(float value);
    void setEnergy(float value);
    void applyPermanentVitalBuff(float percentage);  // Recompensa del Set de Pelea (+25%)
};