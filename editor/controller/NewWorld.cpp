#include "editor/controller/NewWorld.h"

#include <cstddef>
#include <cstdint>
#include <string>

#include "common/constants/model/DungeonLimits.h"

namespace {

// Tamaño de cada zona, en celdas. Equivalen a las medidas provisorias del servidor (MapLayout.h:
// granja 1000, mercado 800, centro comunitario 600 y mazmorra 500 unidades) a razón de 16 unidades
// por celda, redondeadas. Se escriben a mano, y no se calculan, porque la cuenta da medias celdas
// (1000 / 16 = 62,5) y el redondeo no es obvio.
constexpr int32_t FARM_SIZE = 62;
constexpr int32_t MARKET_SIZE = 50;
constexpr int32_t COMMUNITY_CENTER_SIZE = 38;
constexpr int32_t DUNGEON_LEVEL_SIZE = 31;

// La cabaña no tiene medida en MapLayout.h. Es más grande de lo que haría falta solo para las 4
// camas porque el jugador la decora con muebles.
constexpr int32_t CABIN_WIDTH = 16;
constexpr int32_t CABIN_HEIGHT = 12;

// Una zona vacía: sin suelo ni objetos, y con el borde bloqueado y el interior libre.
Zone makeEmptyZone(const std::string& name, MapZone type, int32_t width, int32_t height) {
    Zone zone{};
    zone.name = name;
    zone.type = type;
    zone.width = width;
    zone.height = height;

    const auto cells = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    zone.ground.cells.assign(cells, 0);
    zone.objects.cells.assign(cells, 0);
    zone.collision.cells.assign(cells, 0);

    for (int32_t x = 0; x < width; ++x) {
        zone.collision.cells[zone.index(x, 0)] = 1;           // borde de arriba
        zone.collision.cells[zone.index(x, height - 1)] = 1;  // borde de abajo
    }
    for (int32_t y = 0; y < height; ++y) {
        zone.collision.cells[zone.index(0, y)] = 1;          // borde de la izquierda
        zone.collision.cells[zone.index(width - 1, y)] = 1;  // borde de la derecha
    }
    return zone;
}

}  // namespace

WorldMap createNewWorld(const std::string& name) {
    WorldMap map{};
    map.name = name;

    map.farm = makeEmptyZone("Granja", MapZone::FARM, FARM_SIZE, FARM_SIZE);
    map.cabin = makeEmptyZone("Cabaña", MapZone::CABIN, CABIN_WIDTH, CABIN_HEIGHT);
    map.townMarket = makeEmptyZone("Mercado", MapZone::TOWN_MARKET, MARKET_SIZE, MARKET_SIZE);
    map.communityCenter = makeEmptyZone("Centro comunitario", MapZone::COMMUNITY_CENTER,
                                        COMMUNITY_CENTER_SIZE, COMMUNITY_CENTER_SIZE);

    for (uint8_t n = DUNGEON_MIN_LEVEL; n <= DUNGEON_MAX_LEVEL; ++n) {
        map.dungeon.push_back(makeEmptyZone("Mazmorra nivel " + std::to_string(n), MapZone::DUNGEON,
                                            DUNGEON_LEVEL_SIZE, DUNGEON_LEVEL_SIZE));
    }
    return map;
}
