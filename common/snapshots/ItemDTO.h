#ifndef ITEM_DTO_H
#define ITEM_DTO_H
#include <cstdint>
// DTO para representar un ítem del inventario (herramientas, semillas, cosechas, etc.)
struct ItemDTO {
    uint16_t itemId{0};
    uint8_t count{0};
    uint8_t quality{1};
    uint8_t slot{0};  // ranura del inventario (0-8); 0 en ítems sueltos en el suelo
};
#endif  // ITEM_DTO_H
