#include "editor/controller/CellCommand.h"

#include <stdexcept>

Layer& CellCommand::findLayer(WorldMap& map) const {
    Zone* foundZone = map.findZone(zone.zone, zone.level);
    if (foundZone == nullptr) {
        throw std::logic_error("CellCommand: la zona no existe en el mapa");
    }
    return layerOf(*foundZone, layer);
}

void CellCommand::apply(WorldMap& map) {
    Layer& target = findLayer(map);
    for (const CellChange& change: changes) {
        target.cells.at(change.index) = change.after;
    }
}

void CellCommand::revert(WorldMap& map) {
    Layer& target = findLayer(map);
    for (const CellChange& change: changes) {
        target.cells.at(change.index) = change.before;
    }
}
