#ifndef GROUND_ITEM_H
#define GROUND_ITEM_H

#include "server/model/entities/item.h"
#include "server/model/map/mapTypes.h"

// Ítem tirado en el suelo (por ejemplo, cuando el inventario está lleno).
// La posición incluye zona y nivel de mazmorra para no mezclar objetos de mapas distintos.
struct GroundItem {
    ItemStack stack{};
    MapPosition position;
};

#endif  // GROUND_ITEM_H
