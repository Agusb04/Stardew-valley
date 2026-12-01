#include "server/model/entities/player.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>

#include "server/constants/model/StartingLoadout.h"
#include "server/contracts/persistence/SaveError.h"
#include "server/model/items/ItemCatalog.h"
#include "server/model/persistence/ItemConversion.h"

namespace {

// Reglas del enunciado (no son parámetros de balance del TOML)
constexpr float LOW_ENERGY_RATIO = 0.10f;          // Energía <= 10% -> mitad de velocidad
constexpr float LOW_HEALTH_RATIO = 0.20f;          // Vida <= 20% -> mitad de efectividad
constexpr float PENALIZED_MULTIPLIER = 0.5f;       // Mitad de velocidad / efectividad
constexpr float NOT_IN_BED_RECOVERY_RATIO = 0.5f;  // Sin dormir en la cama: recupera la mitad

// Toma nombre y tipo del catálogo para que el id, el nombre y el tipo nunca queden desalineados.
ItemStack makeStartingTool(ItemId id) {
    const ItemDefinition* definition = ItemCatalog::getInstance().getDefinition(id);
    if (definition == nullptr) {
        throw std::logic_error("Herramienta inicial ausente del catálogo de ítems");
    }
    return ItemStack{
            {static_cast<uint16_t>(id), definition->name, definition->type, true, QualityLevel{}}};
}

}  // namespace

Player::Player(uint16_t id, std::string name, Position startingPosition,
               uint32_t startingGoldenCoins, const PlayerConfig& config,
               CharacterAppearance appearance):
        id(id),
        name(std::move(name)),
        mapPosition{startingPosition, MapZone::FARM, 0},
        maxHealth(config.initial_health),
        currentHealth(config.initial_health),
        healthRegenPerSecond(config.health_regen_per_second),
        healthRegenDelaySeconds(config.health_regen_delay_seconds),
        maxEnergy(config.initial_energy),
        currentEnergy(config.initial_energy),
        weaponDamage(config.weapon_damage),
        movementSpeed(config.movement_speed),
        goldenCoins(startingGoldenCoins),
        appearance(appearance) {
    for (const ItemId toolId: STARTING_TOOLS) {
        inventory.addItem(makeStartingTool(toolId));
    }
}

void Player::updateStates() {
    // Si la energía o la vida llegan a 0, cae inconsciente
    if (currentEnergy <= 0.0f || currentHealth <= 0.0f) {
        currentEnergy = std::max(0.0f, currentEnergy);
        currentHealth = std::max(0.0f, currentHealth);
        isUnconscious = true;
        unconsciousBedPending = true;
    }
}

float Player::getSpeedMultiplier() const {
    if (isUnconscious)
        return 0.0f;

    // Regla de Enunciado: Energía <= 10% reduce velocidad al 50%
    if (currentEnergy <= maxEnergy * LOW_ENERGY_RATIO) {
        return PENALIZED_MULTIPLIER;
    }
    return 1.0f;
}

float Player::getEffectivenessMultiplier() const {
    if (isUnconscious)
        return 0.0f;

    // Regla de Enunciado: Vida <= 20% reduce efectividad de acciones/ataques al 50%
    if (currentHealth <= maxHealth * LOW_HEALTH_RATIO) {
        return PENALIZED_MULTIPLIER;
    }
    return 1.0f;
}

void Player::move(float dx, float dy, float deltaTime) {
    if (isUnconscious)
        return;

    if (dx != 0.0f || dy != 0.0f) {
        if (std::abs(dx) >= std::abs(dy)) {
            facingDirection = dx < 0.0f ? Direction::LEFT : Direction::RIGHT;
        } else {
            facingDirection = dy < 0.0f ? Direction::UP : Direction::DOWN;
        }
    }

    const float effectiveSpeed = movementSpeed * getSpeedMultiplier();

    mapPosition.position.x += dx * effectiveSpeed * deltaTime;
    mapPosition.position.y += dy * effectiveSpeed * deltaTime;
}

void Player::consumeEnergy(float amount) {
    if (isUnconscious)
        return;

    currentEnergy -= amount;
    updateStates();
}

void Player::takeDamage(float amount) {
    if (isUnconscious)
        return;

    currentHealth -= amount;
    secondsSinceDamage = 0.0f;
    updateStates();
}

void Player::heal(float amount) {
    if (isUnconscious)
        return;

    currentHealth = std::min(maxHealth, currentHealth + amount);
}

void Player::regenerateHealth(float deltaTime) {
    if (isUnconscious || currentHealth <= 0.0f || healthRegenPerSecond <= 0.0f) {
        return;
    }
    // La vida se recupera recién después de un rato sin recibir daño.
    secondsSinceDamage += deltaTime;
    if (secondsSinceDamage < healthRegenDelaySeconds) {
        return;
    }
    heal(healthRegenPerSecond * deltaTime);
}

void Player::restoreEnergy(float amount) {
    if (isUnconscious)
        return;

    currentEnergy = std::min(maxEnergy, currentEnergy + amount);
}

void Player::startNewDay(bool sleptInBed) {
    isUnconscious = false;
    unconsciousBedPending = false;
    readyForNextDay = false;

    // Regla de Enunciado: Si durmió a tiempo recupera 100%, si no (o cayó inconsciente) recupera
    // 50%
    if (sleptInBed) {
        currentHealth = maxHealth;
        currentEnergy = maxEnergy;
    } else {
        currentHealth = maxHealth * NOT_IN_BED_RECOVERY_RATIO;
        currentEnergy = maxEnergy * NOT_IN_BED_RECOVERY_RATIO;
    }
}

void Player::revive(float healthRatio, float energyRatio) {
    if (!isUnconscious) {
        return;
    }
    isUnconscious = false;
    unconsciousBedPending = false;
    currentHealth = std::clamp(maxHealth * std::clamp(healthRatio, 0.0F, 1.0F), 1.0F, maxHealth);
    currentEnergy = std::clamp(maxEnergy * std::clamp(energyRatio, 0.0F, 1.0F), 1.0F, maxEnergy);
}

void Player::setReadyForNextDay(bool ready) { readyForNextDay = ready; }

bool Player::isReadyForNextDay() const { return readyForNextDay; }

bool Player::selectSlot(uint8_t slot) {
    if (slot >= INVENTORY_CAPACITY) {
        return false;
    }
    selectedSlot = slot;
    return true;
}

void Player::addGoldenCoins(uint32_t amount) {
    const uint64_t total = static_cast<uint64_t>(goldenCoins) + amount;
    goldenCoins = total > UINT32_MAX ? UINT32_MAX : static_cast<uint32_t>(total);
}

bool Player::deductGoldenCoins(uint32_t amount) {
    if (goldenCoins >= amount) {
        goldenCoins -= amount;
        return true;
    }
    return false;
}

bool Player::canAddItem(const ItemStack& stack) const { return inventory.canAdd(stack); }

bool Player::addItem(const ItemStack& stack) { return inventory.addItem(stack); }

uint32_t Player::countItem(uint16_t itemId) const { return inventory.countItem(itemId); }

bool Player::hasItemQuantity(uint16_t itemId, uint8_t quantity) const {
    return countItem(itemId) >= quantity;
}

bool Player::removeItem(uint8_t slotIndex, uint8_t quantity) {
    return inventory.removeItem(slotIndex, quantity);
}

bool Player::removeItemById(uint16_t itemId, uint8_t quantity) {
    if (quantity == 0)
        return true;
    if (!canDiscardItem(itemId)) {
        return false;
    }
    return inventory.removeItemById(
            ItemStack{Item{itemId, "", ItemType::CROP, false, QualityLevel{}}, quantity});
}

bool Player::canDiscardItem(uint16_t itemId) {
    const auto* def = ItemCatalog::getInstance().getDefinition(static_cast<ItemId>(itemId));
    return def != nullptr && def->isTradable;
}

bool Player::isItemTradable(uint16_t itemId) { return canDiscardItem(itemId); }

std::optional<ItemStack> Player::getInventorySlot(uint8_t slotIndex) const {
    return inventory.getSlot(slotIndex);
}

bool Player::isHoldingTool(uint8_t slotIndex) const { return inventory.isTool(slotIndex); }

// Soporte para Cheats y Recompensas del Centro Comunitario
void Player::setHealth(float value) {
    currentHealth = std::clamp(value, 0.0f, maxHealth);
    updateStates();
}

void Player::setEnergy(float value) {
    currentEnergy = std::clamp(value, 0.0f, maxEnergy);
    updateStates();
}

void Player::applyPermanentVitalBuff(float percentage) {
    maxHealth *= (1.0f + percentage);
    maxEnergy *= (1.0f + percentage);
    currentHealth = maxHealth;
    currentEnergy = maxEnergy;
}

PlayerSave Player::toSave() const {
    PlayerSave save;
    save.name = name;
    save.zone = static_cast<uint8_t>(mapPosition.zone);
    save.dungeonLevel = mapPosition.dungeonLevel;
    save.x = mapPosition.position.x;
    save.y = mapPosition.position.y;
    save.maxHealth = maxHealth;
    save.health = currentHealth;
    save.maxEnergy = maxEnergy;
    save.energy = currentEnergy;
    save.weaponDamage = weaponDamage;
    save.movementSpeed = movementSpeed;
    save.facing = static_cast<uint8_t>(facingDirection);
    save.gold = goldenCoins;
    save.skinIndex = appearance.skinIndex;
    save.hairIndex = appearance.hairIndex;
    save.hairColorIndex = appearance.hairColorIndex;
    save.shirtIndex = appearance.shirtIndex;
    save.pantsIndex = appearance.pantsIndex;
    save.hatIndex = appearance.hatIndex;
    save.accessoryIndex = appearance.accessoryIndex;
    save.selectedSlot = selectedSlot;
    save.unconscious = isUnconscious;
    save.readyForNextDay = readyForNextDay;
    for (uint8_t slot = 0; slot < inventory.getCapacity(); ++slot) {
        const std::optional<ItemStack> stack = inventory.getSlot(slot);
        if (stack.has_value()) {
            save.inventory.push_back({slot, ItemConversion::toSave(*stack)});
        }
    }
    return save;
}

void Player::restore(const PlayerSave& save) {
    if (save.zone > static_cast<uint8_t>(MapZone::ROBIN_SHOP) || save.facing > 3 ||
        save.selectedSlot >= inventory.getCapacity()) {
        throw SaveError("Guardado inválido: jugador '" + save.name +
                        "' con valores fuera de rango");
    }
    // Primero se valida todo el inventario, así un guardado inválido no deja al jugador a medias.
    Inventory restored(inventory.getCapacity());
    const bool invalidSlot = std::any_of(
            save.inventory.begin(), save.inventory.end(),
            [&restored](const InventorySlotSave& slot) {
                return !restored.setSlot(slot.slot, ItemConversion::fromSave(slot.item));
            });
    if (invalidSlot) {
        throw SaveError("Guardado inválido: slot de inventario fuera de rango");
    }

    mapPosition = MapPosition{Position{save.x, save.y}, static_cast<MapZone>(save.zone),
                              save.dungeonLevel};
    maxHealth = save.maxHealth;
    currentHealth = save.health;
    maxEnergy = save.maxEnergy;
    currentEnergy = save.energy;
    weaponDamage = save.weaponDamage;
    // La velocidad es un valor de balance de la config: no se restaura del guardado, o una
    // partida vieja quedaría lenta para siempre aunque se cambie `movement_speed`.
    facingDirection = static_cast<Direction>(save.facing);
    goldenCoins = save.gold;
    appearance = CharacterAppearance{save.skinIndex,     save.hairIndex,  save.hairColorIndex,
                                     save.shirtIndex,    save.pantsIndex, save.hatIndex,
                                     save.accessoryIndex};
    selectedSlot = save.selectedSlot;
    isUnconscious = save.unconscious;
    readyForNextDay = save.readyForNextDay;
    inventory = std::move(restored);
}
