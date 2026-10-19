#include "server/model/entities/player.h"

#include <algorithm>

Player::Player(uint16_t id, std::string name, float starting_pos_x, float starting_pos_y,
               uint32_t starting_golden_coins):
        id(id),
        name(std::move(name)),
        pos_x(starting_pos_x),
        pos_y(starting_pos_y),
        golden_coins(starting_golden_coins) {

    inventory.add_item({1, "Pico", ItemType::TOOL_PICKAXE, true});
    inventory.add_item({2, "Regadera", ItemType::TOOL_WATERING_CAN, true});
    inventory.add_item({3, "Pala", ItemType::TOOL_SHOVEL, true});
    inventory.add_item({4, "Espada", ItemType::TOOL_SWORD, true});
}

void Player::update_states() {
    // Si la energía o la vida llegan a 0, cae inconsciente
    if (current_energy <= 0.0f || current_health <= 0.0f) {
        current_energy = std::max(0.0f, current_energy);
        current_health = std::max(0.0f, current_health);
        is_unconscious = true;
    }
}

float Player::get_speed_multiplier() const {
    if (is_unconscious)
        return 0.0f;

    // Regla de Enunciado: Energía <= 10% reduce velocidad al 50%
    if (current_energy <= max_energy * 0.10f) {
        return 0.5f;
    }
    return 1.0f;
}

float Player::get_effectiveness_multiplier() const {
    if (is_unconscious)
        return 0.0f;

    // Regla de Enunciado: Vida <= 20% reduce efectividad de acciones/ataques al 50%
    if (current_health <= max_health * 0.20f) {
        return 0.5f;
    }
    return 1.0f;
}

void Player::move(float dx, float dy, float delta_time) {
    if (is_unconscious)
        return;

    constexpr float BASE_SPEED = 100.0f;
    float effective_speed = BASE_SPEED * get_speed_multiplier();

    pos_x += dx * effective_speed * delta_time;
    pos_y += dy * effective_speed * delta_time;
}

void Player::consume_energy(float amount) {
    if (is_unconscious)
        return;

    current_energy -= amount;
    update_states();
}

void Player::take_damage(float amount) {
    if (is_unconscious)
        return;

    current_health -= amount;
    update_states();
}

void Player::heal(float amount) {
    if (is_unconscious)
        return;

    current_health = std::min(max_health, current_health + amount);
}

void Player::restore_energy(float amount) {
    if (is_unconscious)
        return;

    current_energy = std::min(max_energy, current_energy + amount);
}

void Player::start_new_day(bool slept_in_bed) {
    is_unconscious = false;
    ready_for_next_day = false;

    // Regla de Enunciado: Si durmió a tiempo recupera 100%, si no (o cayó inconsciente) recupera
    // 50%
    if (slept_in_bed) {
        current_health = max_health;
        current_energy = max_energy;
    } else {
        current_health = max_health * 0.5f;
        current_energy = max_energy * 0.5f;
    }
}

void Player::set_ready_for_next_day(bool ready) { ready_for_next_day = ready; }

bool Player::is_ready_for_next_day() const { return ready_for_next_day || is_unconscious; }

bool Player::deduct_golden_coins(uint32_t amount) {
    if (golden_coins >= amount) {
        golden_coins -= amount;
        return true;
    }
    return false;
}

bool Player::add_item(const Item& item, uint8_t quantity) {
    return inventory.add_item(item, quantity);
}

bool Player::remove_item(uint8_t slot_index, uint8_t quantity) {
    return inventory.remove_item(slot_index, quantity);
}

std::optional<ItemStack> Player::get_inventory_slot(uint8_t slot_index) const {
    return inventory.get_slot(slot_index);
}

bool Player::is_holding_tool(uint8_t slot_index) const { return inventory.is_tool(slot_index); }

// Soporte para Cheats y Recompensas del Centro Comunitario
void Player::set_health(float value) {
    current_health = std::clamp(value, 0.0f, max_health);
    update_states();
}

void Player::set_energy(float value) {
    current_energy = std::clamp(value, 0.0f, max_energy);
    update_states();
}

void Player::apply_permanent_vital_buff(float percentage) {
    max_health *= (1.0f + percentage);
    max_energy *= (1.0f + percentage);
    current_health = max_health;
    current_energy = max_energy;
}