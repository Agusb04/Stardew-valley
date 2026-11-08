#include "server/model/dungeon/dungeon.h"

#include <stdexcept>

Dungeon::Dungeon(const GameConfig& config): config(config) {
    levels.reserve(10);
    for (uint8_t i = 1; i <= 10; ++i) {
        levels.emplace_back(i, config, nextHordeId);
    }
}

DungeonLevel& Dungeon::getLevel(uint8_t levelNumber) {
    if (levelNumber < 1 || levelNumber > 10) {
        throw std::out_of_range("Nivel de mazmorra inválido. Debe estar entre 1 y 10.");
    }
    return levels[levelNumber - 1];
}

void Dungeon::resetSpawns() {
    for (auto& level: levels) {
        level.populateSpawns();
    }
}

void Dungeon::updateTick(float deltaTime) {
    for (auto& level: levels) {
        level.updateTick(deltaTime);
    }
}
