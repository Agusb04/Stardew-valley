#include "server/model/entities/player.h"

#include <algorithm>

Player::Player(uint16_t id, std::string name, float startingPosX, float startingPosY,
               uint32_t startingGoldenCoins):
        id(id),
        name(std::move(name)),
        posX(startingPosX),
        posY(startingPosY),
        goldenCoins(startingGoldenCoins) {

    inventory.addItem({1, "Pico", ItemType::TOOL_PICKAXE, true});
    inventory.addItem({2, "Regadera", ItemType::TOOL_WATERING_CAN, true});
    inventory.addItem({3, "Pala", ItemType::TOOL_SHOVEL, true});
    inventory.addItem({4, "Espada", ItemType::TOOL_SWORD, true});
}

void Player::updateStates() {
    // Si la energía o la vida llegan a 0, cae inconsciente
    if (currentEnergy <= 0.0f || currentHealth <= 0.0f) {
        currentEnergy = std::max(0.0f, currentEnergy);
        currentHealth = std::max(0.0f, currentHealth);
        isUnconscious = true;
    }
}

float Player::getSpeedMultiplier() const {
    if (isUnconscious)
        return 0.0f;

    // Regla de Enunciado: Energía <= 10% reduce velocidad al 50%
    if (currentEnergy <= maxEnergy * 0.10f) {
        return 0.5f;
    }
    return 1.0f;
}

float Player::getEffectivenessMultiplier() const {
    if (isUnconscious)
        return 0.0f;

    // Regla de Enunciado: Vida <= 20% reduce efectividad de acciones/ataques al 50%
    if (currentHealth <= maxHealth * 0.20f) {
        return 0.5f;
    }
    return 1.0f;
}

void Player::move(float dx, float dy, float deltaTime) {
    if (isUnconscious)
        return;

    constexpr float BASE_SPEED = 100.0f;
    float effectiveSpeed = BASE_SPEED * getSpeedMultiplier();

    posX += dx * effectiveSpeed * deltaTime;
    posY += dy * effectiveSpeed * deltaTime;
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
    updateStates();
}

void Player::heal(float amount) {
    if (isUnconscious)
        return;

    currentHealth = std::min(maxHealth, currentHealth + amount);
}

void Player::restoreEnergy(float amount) {
    if (isUnconscious)
        return;

    currentEnergy = std::min(maxEnergy, currentEnergy + amount);
}

void Player::startNewDay(bool sleptInBed) {
    isUnconscious = false;
    readyForNextDay = false;

    // Regla de Enunciado: Si durmió a tiempo recupera 100%, si no (o cayó inconsciente) recupera
    // 50%
    if (sleptInBed) {
        currentHealth = maxHealth;
        currentEnergy = maxEnergy;
    } else {
        currentHealth = maxHealth * 0.5f;
        currentEnergy = maxEnergy * 0.5f;
    }
}

void Player::setReadyForNextDay(bool ready) { readyForNextDay = ready; }

bool Player::isReadyForNextDay() const { return readyForNextDay || isUnconscious; }

bool Player::deductGoldenCoins(uint32_t amount) {
    if (goldenCoins >= amount) {
        goldenCoins -= amount;
        return true;
    }
    return false;
}

bool Player::addItem(const Item& item, uint8_t quantity) {
    return inventory.addItem(item, quantity);
}

bool Player::removeItem(uint8_t slotIndex, uint8_t quantity) {
    return inventory.removeItem(slotIndex, quantity);
}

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