#ifndef CHEST_H
#define CHEST_H
#pragma once
#include "common/constants/model/MapZone.h"
#include "common/constants/model/Position.h"
#include "server/model/entities/inventory.h"

class Chest: public Inventory {
private:
    uint16_t id;
    Position position;
    MapZone zone;

    static constexpr uint8_t CHEST_CAPACITY = 30;

public:
    Chest(uint16_t id, Position position, MapZone zone = MapZone::FARM):
            Inventory(CHEST_CAPACITY), id(id), position(position), zone(zone) {}

    uint16_t getId() const { return id; }
    Position getPosition() const { return position; }
    void setPosition(const Position& where) { position = where; }
    // Solo se puede guardar en el inventario si no tiene nada adentro.
    bool isEmpty() const {
        for (uint8_t slot = 0; slot < CHEST_CAPACITY; ++slot) {
            if (getSlot(slot).has_value()) {
                return false;
            }
        }
        return true;
    }
    // Zona donde está colocado: la granja o la cabaña.
    MapZone getZone() const { return zone; }
};
#endif
