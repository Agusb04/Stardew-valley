#pragma once

#include <cstddef>

#include "editor/controller/Command.h"

// Agrega un marcador (cama, puerta, NPC...) al final de la lista de marcadores de la zona.
// Para deshacerlo basta con sacar el último de la lista.
class PlaceMarkerCommand: public Command {
public:
    PlaceMarkerCommand(ZoneId zone, Marker marker): zone(zone), marker(marker) {}

    void apply(WorldMap& map) override;
    void revert(WorldMap& map) override;
    ZoneId zoneId() const override { return zone; }

private:
    ZoneId zone;
    Marker marker;
};

// Saca de la lista el marcador que está en la posición `index`.
// Guarda una copia del marcador y su posición para poder devolverlo exactamente al mismo lugar al
// deshacer. El lugar importa: el orden de las camas decide qué jugador usa cuál.
class RemoveMarkerCommand: public Command {
public:
    RemoveMarkerCommand(ZoneId zone, std::size_t index, Marker marker):
            zone(zone), index(index), marker(marker) {}

    void apply(WorldMap& map) override;
    void revert(WorldMap& map) override;
    ZoneId zoneId() const override { return zone; }

private:
    ZoneId zone;
    std::size_t index;
    Marker marker;
};
