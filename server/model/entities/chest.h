#ifndef CHEST_H
#define CHEST_H
#pragma once
#include "common/constants/model/Position.h"
#include "server/model/entities/inventory.h"

class Chest: public Inventory {
private:
    uint16_t id;
    Position position;

    static constexpr uint8_t CHEST_CAPACITY = 30;

public:
    Chest(uint16_t id, Position position): Inventory(CHEST_CAPACITY), id(id), position(position) {}

    uint16_t getId() const { return id; }
    Position getPosition() const { return position; }
};
#endif
