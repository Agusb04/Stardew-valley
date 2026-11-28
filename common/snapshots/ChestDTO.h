#ifndef CHEST_DTO_H
#define CHEST_DTO_H

#include <cstdint>
#include <vector>

#include "ItemDTO.h"

// Contenido de un cofre de la granja. Usa el mismo formato de ítem que el inventario del jugador.
struct ChestDTO {
    uint16_t chestId{0};
    std::vector<ItemDTO> items;
};

#endif  // CHEST_DTO_H
