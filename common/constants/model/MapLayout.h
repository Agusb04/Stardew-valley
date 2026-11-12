#ifndef MAP_LAYOUT_H
#define MAP_LAYOUT_H

#include "common/constants/model/Position.h"

// Disposición provisoria del mapa. Cuando existan archivos de mapa (editor), GameMap leerá estas
// posiciones y límites de ahí en lugar de estas constantes.
namespace MapLayout {

// Límite máximo (inclusive) de coordenadas caminables en cada zona; el mínimo es 0.
inline constexpr float FARM_SIZE = 1000.0f;
inline constexpr float TOWN_MARKET_SIZE = 800.0f;
inline constexpr float COMMUNITY_CENTER_SIZE = 600.0f;
inline constexpr float DUNGEON_SIZE = 500.0f;

// Puntos de interés
inline constexpr Position FARM_HOUSE{100.0f, 100.0f};
inline constexpr Position PLAYER_BED{105.0f, 105.0f};
inline constexpr Position MARKET_PIERRE{200.0f, 300.0f};
inline constexpr Position MARKET_CLINT{250.0f, 300.0f};
inline constexpr Position MARKET_MARNIE{200.0f, 350.0f};
inline constexpr Position MARKET_ROBIN{250.0f, 350.0f};
inline constexpr Position COMMUNITY_CENTER_ENTRANCE{400.0f, 150.0f};
inline constexpr Position DUNGEON_ENTRANCE{50.0f, 50.0f};

}  // namespace MapLayout

#endif  // MAP_LAYOUT_H
