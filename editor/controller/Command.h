#pragma once

#include "common/map/MapData.h"

// Identifica una zona del mapa: su tipo (FARM, CABIN, TOWN_MARKET, COMMUNITY_CENTER o DUNGEON) y
// el nivel.
using ZoneId = Destination;

class Command {
public:
    virtual ~Command() = default;

    // Hace el cambio sobre el mapa.
    virtual void apply(WorldMap& map) = 0;

    // Deja el mapa como estaba antes de apply().
    virtual void revert(WorldMap& map) = 0;

    // La zona que este cambio modifica. La ventana lo usa para saber qué zona volver a dibujar.
    virtual ZoneId zoneId() const = 0;
};
