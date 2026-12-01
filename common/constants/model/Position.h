#ifndef POSITION_H
#define POSITION_H

#include <cstdint>

struct Position {
    float x{0.0f};
    float y{0.0f};

    bool operator==(const Position& other) const { return x == other.x && y == other.y; }
};

#endif
