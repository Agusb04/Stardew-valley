#pragma once

#include <cstdint>
#include <unordered_map>

#include "server/model/farming/farmTile.h"

class Farm {
private:
    std::unordered_map<uint32_t, FarmTile> tiles;

    uint32_t makeKey(uint16_t x, uint16_t y) const { return (static_cast<uint32_t>(x) << 16) | y; }

public:
    Farm() = default;

    FarmTile& getOrCreateTile(uint16_t x, uint16_t y) {
        uint32_t key = makeKey(x, y);
        auto it = tiles.find(key);
        if (it == tiles.end()) {
            auto [insertedIt, success] = tiles.emplace(key, FarmTile(x, y));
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