#pragma once

#include <cstdint>
#include <unordered_map>

#include "server/model/farming/farm_tile.h"

class Farm {
private:
    std::unordered_map<uint32_t, FarmTile> tiles;

    uint32_t make_key(uint16_t x, uint16_t y) const { return (static_cast<uint32_t>(x) << 16) | y; }

public:
    Farm() = default;

    FarmTile& get_or_create_tile(uint16_t x, uint16_t y) {
        uint32_t key = make_key(x, y);
        auto it = tiles.find(key);
        if (it == tiles.end()) {
            auto [inserted_it, success] = tiles.emplace(key, FarmTile(x, y));
            return inserted_it->second;
        }
        return it->second;
    }

    void advance_day() {
        for (auto& [key, tile]: tiles) {
            tile.advance_day();
        }
    }
};