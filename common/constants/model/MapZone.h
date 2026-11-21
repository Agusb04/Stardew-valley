#ifndef MAP_ZONE_H
#define MAP_ZONE_H
#include <cstdint>

enum class MapZone : uint8_t {
    FARM,         // Granja (casa, cultivos, animales)
    TOWN_MARKET,  // Mercado (Marnie, Clint, Pierre, Robin)
    COMMUNITY_CENTER,
    DUNGEON,  // Mazmorra (niveles 1 a 10)
    CABIN,    // Interior de la cabaña. Va al final para no cambiar el valor de las demás zonas.

    // Mapa mundi del editor. Cada comerciante tiene una zona exterior (_LAND), con su cabaña, y el
    // interior de esa cabaña (_SHOP). Las zonas del centro comunitario y de la entrada a la
    // mazmorra también son exteriores. Van al final, igual que CABIN, para no cambiar los valores
    // anteriores ni invalidar partidas guardadas.
    PIERRE_LAND,
    CLINT_LAND,
    MARNIE_LAND,
    ROBIN_LAND,
    COMMUNITY_CENTER_LAND,
    DUNGEON_LAND,
    PIERRE_SHOP,
    CLINT_SHOP,
    MARNIE_SHOP,
    ROBIN_SHOP
};
#endif
