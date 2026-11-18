#pragma once

#include <cmath>
#include <cstdint>

#include "common/constants/model/Direction.h"
#include "common/constants/model/Position.h"

namespace TileGrid {

// Una unidad de posición del mundo representa un tile lógico.
constexpr float TILE_SIZE = 1.0f;

struct Index {
    int32_t x;
    int32_t y;
};

inline Index toIndex(const Position& position) {
    return {static_cast<int32_t>(std::floor(position.x / TILE_SIZE)),
            static_cast<int32_t>(std::floor(position.y / TILE_SIZE))};
}

inline Position origin(const Index& index) {
    return {static_cast<float>(index.x) * TILE_SIZE, static_cast<float>(index.y) * TILE_SIZE};
}

inline Position origin(const Position& position) { return origin(toIndex(position)); }

inline Position adjacent(const Position& position, Direction direction) {
    Index index = toIndex(position);

    switch (direction) {
        case Direction::UP:
            --index.y;
            break;
        case Direction::DOWN:
            ++index.y;
            break;
        case Direction::LEFT:
            --index.x;
            break;
        case Direction::RIGHT:
            ++index.x;
            break;
    }

    return origin(index);
}

inline bool sameTile(const Position& first, const Position& second) {
    const Index firstIndex = toIndex(first);
    const Index secondIndex = toIndex(second);
    return firstIndex.x == secondIndex.x && firstIndex.y == secondIndex.y;
}

}  // namespace TileGrid
