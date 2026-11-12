#include "server/model/dungeon/dungeon.h"

#include <memory>
#include <stdexcept>
#include <string>

#include "common/constants/model/DungeonLimits.h"

Dungeon::Dungeon(const GameConfig& config):
        hordeIds(std::make_shared<HordeIdGenerator>()), config(config) {
    levels.reserve(DUNGEON_MAX_LEVEL);
    for (uint8_t i = DUNGEON_MIN_LEVEL; i <= DUNGEON_MAX_LEVEL; ++i) {
        levels.emplace_back(i, config, hordeIds);
    }
}

DungeonLevel& Dungeon::getLevel(uint8_t levelNumber) {
    if (levelNumber < DUNGEON_MIN_LEVEL || levelNumber > DUNGEON_MAX_LEVEL) {
        throw std::out_of_range("Nivel de mazmorra inválido. Debe estar entre " +
                                std::to_string(DUNGEON_MIN_LEVEL) + " y " +
                                std::to_string(DUNGEON_MAX_LEVEL) + ".");
    }
    return levels[levelNumber - DUNGEON_MIN_LEVEL];
}

const DungeonLevel& Dungeon::getLevel(uint8_t levelNumber) const {
    if (levelNumber < DUNGEON_MIN_LEVEL || levelNumber > DUNGEON_MAX_LEVEL) {
        throw std::out_of_range("Nivel de mazmorra inválido. Debe estar entre " +
                                std::to_string(DUNGEON_MIN_LEVEL) + " y " +
                                std::to_string(DUNGEON_MAX_LEVEL) + ".");
    }
    return levels[levelNumber - DUNGEON_MIN_LEVEL];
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
