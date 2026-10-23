#pragma once

#include <cstdint>
#include <unordered_map>

#include "common/constants/model/Position.h"
#include "server/model/farming/farmTile.h"

class Farm {
private:
    std::unordered_map<Position, FarmTile> tiles;

public:
    Farm() = default;

    FarmTile& getOrCreateTile(float x, float y) {
        Position pos{x, y};
        auto it = tiles.find(pos);
        if (it == tiles.end()) {
            auto [insertedIt, success] = tiles.emplace(pos, FarmTile(x, y));
            return insertedIt->second;
        }
        return it->second;
    }

    void advanceDay() {
        for (auto& [key, tile]: tiles) {
            tile.advanceDay();
        }
    }
};