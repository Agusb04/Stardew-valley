#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "common/map/MapData.h"

// Revisa que un WorldMap completo sea un mundo jugable. El cargador (MapSerializer) solo comprueba
// que cada dato esté bien formado; acá se comprueban las reglas del enunciado y la coherencia entre
// zonas (puertas emparejadas, 10 niveles de mazmorra, los 4 comerciantes, una cama por jugador...).
class MapValidator {
public:
    // Devuelve un mensaje por cada problema encontrado; la lista vacía significa mapa válido.
    // maxPlayers es game.max_players: la cabaña necesita al menos una cama por jugador.
    static std::vector<std::string> validate(const WorldMap& map, std::size_t maxPlayers);
};
