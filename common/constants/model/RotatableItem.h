#ifndef ROTATABLE_ITEM_H
#define ROTATABLE_ITEM_H

#include <cstdint>

#include "ItemId.h"

// Muebles que se ven distinto al girarlos: la silla mira para el otro lado y la valla pasa a
// vertical. El resto se ve igual espejado, así que no se puede girar.
inline bool isRotatableDecoration(uint16_t itemId) {
    return itemId == static_cast<uint16_t>(ItemId::CHAIR) ||
           itemId == static_cast<uint16_t>(ItemId::FENCE);
}

#endif  // ROTATABLE_ITEM_H
