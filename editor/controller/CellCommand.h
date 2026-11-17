#pragma once

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "editor/controller/Command.h"
#include "editor/controller/LayerId.h"

// El cambio de UNA celda de una capa: cuál era su valor antes y cuál es el nuevo.
struct CellChange {
    std::size_t index;  // posición de la celda en la capa (y * width + x)
    uint16_t before;    // valor que tenía
    uint16_t after;     // valor nuevo
};


class CellCommand: public Command {
public:
    CellCommand(ZoneId zone, LayerId layer, std::vector<CellChange> changes):
            zone(zone), layer(layer), changes(std::move(changes)) {}

    // "override" avisa que estos métodos reemplazan a los de la clase Command.
    void apply(WorldMap& map) override;
    void revert(WorldMap& map) override;
    ZoneId zoneId() const override { return zone; }

private:
    // Busca en el mapa la capa que hay que modificar.
    Layer& findLayer(WorldMap& map) const;

    ZoneId zone;
    LayerId layer;
    std::vector<CellChange> changes;
};
