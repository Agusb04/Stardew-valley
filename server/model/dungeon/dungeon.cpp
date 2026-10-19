#include "server/model/dungeon/dungeon.h"

#include <stdexcept>

Dungeon::Dungeon() {
    levels.reserve(10);
    for (uint8_t i = 1; i <= 10; ++i) {
        levels.emplace_back(i);
    }
}

DungeonLevel& Dungeon::get_level(uint8_t level_number) {
    if (level_number < 1 || level_number > 10) {
        throw std::out_of_range("Nivel de mazmorra inválido. Debe estar entre 1 y 10.");
    }
    return levels[level_number - 1];
}

void Dungeon::reset_spawns() {
    for (auto& level: levels) {
        level.populate_spawns();
    }
}

void Dungeon::update_tick(float delta_time) {
    for (auto& level: levels) {
        level.update_tick(delta_time);
    }
}