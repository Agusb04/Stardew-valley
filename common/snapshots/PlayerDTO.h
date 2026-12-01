#ifndef PLAYER_DTO_H
#define PLAYER_DTO_H
#include <cstdint>
#include <string>
#include <vector>

#include "ItemDTO.h"
#include "common/constants/model/CharacterAppearance.h"
// DTO para representar a los jugadores conectados
struct PlayerDTO {
    uint16_t id{0};
    std::string name;
    uint16_t x{0};
    uint16_t y{0};
    uint8_t direction{0};  // Mapeado a Direction.h
    uint8_t state{0};      // Mapeado a PlayerState.h
    uint16_t hp{0};
    uint16_t maxHp{0};
    uint16_t energy{0};
    uint16_t maxEnergy{0};
    uint32_t gold{0};
    uint8_t selectedSlot{0};         // Slot de la hotbar actualmente seleccionado (0 a 8)
    uint16_t heldItemId{0};          // Ítem en la mano (0 = nada); visible para todos los clientes
    std::vector<ItemDTO> inventory;  // Se completa únicamente para el jugador dueño de este cliente
    CharacterAppearance appearance;
    uint8_t zone{0};          // Mapeado a MapZone.h
    uint8_t dungeonLevel{0};  // Nivel actual si zone == DUNGEON
    uint8_t sleeping{0};      // 1 si está acostado esperando que termine el día
};
#endif  // PLAYER_DTO_H
