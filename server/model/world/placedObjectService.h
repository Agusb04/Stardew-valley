#ifndef PLACED_OBJECT_SERVICE_H
#define PLACED_OBJECT_SERVICE_H

#include <cstdint>
#include <utility>

#include "common/constants/model/Position.h"

class Farm;
class GameMap;
class PlayerService;
class WorldObjectService;

// Responsable de los objetos que se colocan en el mundo: cofres, muebles y animales.
// Antes esta lógica vivía dentro de GameWorld; acá recibe explícitamente sus dependencias.
class PlacedObjectService {
private:
    PlayerService& players;
    WorldObjectService& objects;
    const GameMap& map;
    Farm& farm;

public:
    PlacedObjectService(PlayerService& players, WorldObjectService& objects, const GameMap& map,
                        Farm& farm);

    // Coloca el ítem del slot: cofre, decoración o animal.
    bool place(uint16_t playerId, uint8_t slot, const Position& position);
    // Mueve un objeto colocado; la zona se toma de donde esté el jugador.
    bool move(uint16_t playerId, uint16_t objectId, uint8_t objectType, const Position& position);
    // Devuelve el objeto al inventario; un cofre solo si está vacío.
    bool rotate(uint16_t playerId, uint16_t objectId);
    bool pickup(uint16_t playerId, uint16_t objectId, uint8_t objectType);
};

#endif  // PLACED_OBJECT_SERVICE_H
