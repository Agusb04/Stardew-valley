#pragma once

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>

#include "common/config/game_config.h"
#include "common/constants/model/CharacterAppearance.h"
#include "common/constants/model/Direction.h"
#include "common/constants/model/PlayerState.h"
#include "common/constants/model/Position.h"
#include "server/contracts/persistence/SaveData.h"
#include "server/model/entities/inventory.h"
#include "server/model/map/mapTypes.h"

class Player {
private:
    uint16_t id;
    std::string name;

    // Posición en el mapa (zona, nivel de mazmorra y coordenadas)
    MapPosition mapPosition;

    // Atributos vitales
    float maxHealth;
    float currentHealth;
    float healthRegenPerSecond;
    float healthRegenDelaySeconds;
    float secondsSinceDamage{0.0F};

    float maxEnergy;
    float currentEnergy;

    float weaponDamage;
    float movementSpeed;
    Direction facingDirection{Direction::DOWN};

    // Dinero
    uint32_t goldenCoins{0};

    CharacterAppearance appearance;
    uint8_t selectedSlot{0};
    uint8_t bedIndex{0};                // cuál de las camas de la cabaña es la suya
    bool unconsciousBedPending{false};  // hay que mandarlo a su cama tras caer inconsciente

    // Estado del ciclo diario
    bool isUnconscious{false};
    bool readyForNextDay{false};
    PlayerState actionState{PlayerState::NORMAL};
    float actionSeconds{0.0F};

    Inventory inventory;

    void updateStates();

public:
    Player(uint16_t id, std::string name, Position startingPosition, uint32_t startingGoldenCoins,
           const PlayerConfig& config, CharacterAppearance appearance = {});

    // Movimiento
    void move(float dx, float dy, float deltaTime);
    float getMovementSpeed() const { return movementSpeed; }
    float getSpeedMultiplier() const;
    Direction getFacingDirection() const { return facingDirection; }
    void setFacingDirection(Direction direction) { facingDirection = direction; }

    // Posición en el mapa
    const MapPosition& getMapPosition() const { return mapPosition; }
    void setMapPosition(const MapPosition& position) { mapPosition = position; }

    // Modificadores de eficacia de combate/herramientas (Enunciado: Vida <= 20% -> 50% efectividad)
    float getEffectivenessMultiplier() const;

    // Gestión de vida y energía
    void consumeEnergy(float amount);
    void takeDamage(float amount);
    void heal(float amount);
    static constexpr uint8_t NO_BED = 255;
    uint8_t getBedIndex() const { return bedIndex; }
    void setBedIndex(uint8_t index) { bedIndex = index; }
    bool takeUnconsciousBedPending() {
        const bool pending = unconsciousBedPending;
        unconsciousBedPending = false;
        return pending;
    }
    // Recuperación pasiva de vida con el paso del tiempo.
    void regenerateHealth(float deltaTime);
    void restoreEnergy(float amount);

    // Transición de día
    void startNewDay(bool sleptInBed);
    void setReadyForNextDay(bool ready);

    void markAction(PlayerState state, float duration) {
        actionState = state;
        actionSeconds = duration;
    }
    void markAttacking() { markAction(PlayerState::ATTACKING, 0.25F); }
    void advanceAction(float deltaTime) {
        actionSeconds = std::max(0.0F, actionSeconds - deltaTime);
        if (actionSeconds <= 0.0F) {
            actionState = PlayerState::NORMAL;
        }
    }
    bool hasAction() const { return actionSeconds > 0.0F; }
    PlayerState getActionState() const { return actionState; }
    bool isReadyForNextDay() const;

    // Slot de la hotbar seleccionado.
    bool selectSlot(uint8_t slot);
    uint8_t getSelectedSlot() const { return selectedSlot; }
    const CharacterAppearance& getAppearance() const { return appearance; }

    // Delegación de gestión de Inventario
    bool canAddItem(const ItemStack& stack) const;
    bool addItem(const ItemStack& stack);
    bool removeItem(uint8_t slotIndex, uint8_t quantity = 1);
    // Operaciones por ítem+cantidad, delegadas al inventario.
    uint32_t totalOf(const Item& item) const { return inventory.totalOf(item); }
    uint32_t spaceFor(const Item& item) const { return inventory.spaceFor(item); }
    bool addQuantity(const Item& item, uint32_t quantity) {
        return inventory.addQuantity(item, quantity);
    }
    bool removeQuantity(const Item& item, uint32_t quantity) {
        return inventory.removeQuantity(item, quantity);
    }
    bool removeItemById(uint16_t itemId, uint8_t quantity);
    static bool canDiscardItem(uint16_t itemId);
    static bool isItemTradable(uint16_t itemId);
    uint32_t countItem(uint16_t itemId) const;
    bool hasItemQuantity(uint16_t itemId, uint8_t quantity) const;
    std::optional<ItemStack> getInventorySlot(uint8_t slotIndex) const;
    bool isHoldingTool(uint8_t slotIndex) const;

    // Getters y Setters
    uint16_t getId() const { return id; }
    void setId(uint16_t newId) { id = newId; }
    const std::string& getName() const { return name; }
    Position getPosition() const { return mapPosition.position; }
    float getHealth() const { return currentHealth; }
    float getEnergy() const { return currentEnergy; }
    float getMaxHealth() const { return maxHealth; }
    float getMaxEnergy() const { return maxEnergy; }
    uint32_t getGoldenCoins() const { return goldenCoins; }
    bool getIsUnconscious() const { return isUnconscious; }
    float getWeaponDamage() const { return weaponDamage; }

    // Economía
    void addGoldenCoins(uint32_t amount);
    bool deductGoldenCoins(uint32_t amount);

    // Cheats
    void setHealth(float value);
    void setEnergy(float value);
    // Reaparece tras caer inconsciente con una fracción de la vida y la energía máximas.
    void revive(float healthRatio, float energyRatio);
    void applyPermanentVitalBuff(float percentage);  // Recompensa del Set de Pelea (+25%)

    // Persistencia: estado completo del jugador (sin el id, que cambia al reconectar).
    PlayerSave toSave() const;
    // Reemplaza el estado por el guardado. Lanza SaveError si algo es inválido.
    void restore(const PlayerSave& save);
};
