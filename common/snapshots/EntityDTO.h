#ifndef ENTITY_DTO_H
#define ENTITY_DTO_H
#include <cstdint>
// DTO genérico para las entidades dinámicas del mapa (Cultivos, Animales, Enemigos, Minerales,
// Cofres)
struct EntityDTO {
    uint16_t id{0};
    uint8_t entityType{0};
    uint16_t x{0};
    uint16_t y{0};
    uint16_t subType{0};
    uint8_t state{0};
    uint8_t zone{0};          // Mapeado a MapZone.h
    uint8_t dungeonLevel{0};  // Nivel actual si zone == DUNGEON
};
#endif  // ENTITY_DTO_H
