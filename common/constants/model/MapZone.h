#ifndef MAP_ZONE_H
#define MAP_ZONE_H
#include <cstdint>

enum class MapZone : uint8_t {
    FARM,         // Granja (casa, cultivos, animales)
    TOWN_MARKET,  // Mercado (Marnie, Clint, Pierre, Robin)
    COMMUNITY_CENTER,
    DUNGEON,  // Mazmorra (niveles 1 a 10)
    CABIN     // Interior de la cabaña. Va al final para no cambiar el valor de las demás zonas.
};
#endif
