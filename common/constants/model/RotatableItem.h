#ifndef ROTATABLE_ITEM_H
#define ROTATABLE_ITEM_H

#include <cstdint>

#include "ItemId.h"
#include "common/map/FurnitureCatalog.h"

// Muebles que se ven distinto al girarlos: la silla mira para el otro lado, la valla pasa a
// vertical y los muebles asimétricos (sillones, escritorios, bibliotecas...) giran 90 grados. El
// resto se ve igual espejado, así que no se puede girar.
inline bool isRotatableDecoration(uint16_t itemId) {
    if (itemId == static_cast<uint16_t>(ItemId::CHAIR) ||
        itemId == static_cast<uint16_t>(ItemId::FENCE)) {
        return true;
    }
    const FurnitureDef* furniture = findFurniture(itemId);
    return furniture != nullptr && furniture->rotatable;
}

#endif  // ROTATABLE_ITEM_H
