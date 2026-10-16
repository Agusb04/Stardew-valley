
#include "server/model/entities/player.h"

#include <algorithm>

Player::Player(uint16_t id, std::string name, float starting_pos_x, float starting_pos_y,
               uint32_t starting_golden_coins):
        id(id),
        name(std::move(name)),
        pos_x(starting_pos_x),
        pos_y(starting_pos_y),
        golden_coins(starting_golden_coins) {}
void Player::update_states() {
    if (current_energy <= 0.0f || current_health <= 0.0f) {
        current_energy = std::max(0.0f, current_energy);
        current_health = std::max(0.0f, current_health);
        is_unconscious = true;
    }
}

float Player::get_speed_multiplier() const {
    if (is_unconscious)
        return 0.0f;

    if (current_energy <= max_energy * 0.10f) {
        return 0.5f;
    }
    return 1.0f;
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

    // Si durmió a tiempo recupera 100%, si cayó inconsciente recupera 50%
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
