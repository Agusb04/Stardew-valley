#include "editor/controller/Commands.h"

#include <stdexcept>
#include <vector>

namespace {
Zone& requireZone(WorldMap& map, const ZoneId& id) {
    Zone* zone = map.findZone(id.zone, id.level);
    if (zone == nullptr) {
        throw std::logic_error("Comando del editor: la zona no existe en el mapa");
    }
    return *zone;
}
}  // namespace

Layer& CellCommand::findLayer(WorldMap& map) const {
    return layerOf(requireZone(map, zone), layer);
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

void CompositeCommand::apply(WorldMap& map) {
    for (auto& command: commands) {
        command->apply(map);
    }
}

void CompositeCommand::revert(WorldMap& map) {
    for (auto it = commands.rbegin(); it != commands.rend(); ++it) {
        (*it)->revert(map);
    }
}

void PlaceMarkerCommand::apply(WorldMap& map) { requireZone(map, zone).markers.push_back(marker); }

void PlaceMarkerCommand::revert(WorldMap& map) {
    std::vector<Marker>& markers = requireZone(map, zone).markers;
    if (markers.empty()) {
        throw std::logic_error("PlaceMarkerCommand: no hay ningún marcador para sacar");
    }
    markers.pop_back();
}

void RemoveMarkerCommand::apply(WorldMap& map) {
    std::vector<Marker>& markers = requireZone(map, zone).markers;
    markers.erase(markers.begin() + static_cast<std::ptrdiff_t>(index));
}

void RemoveMarkerCommand::revert(WorldMap& map) {
    std::vector<Marker>& markers = requireZone(map, zone).markers;
    markers.insert(markers.begin() + static_cast<std::ptrdiff_t>(index), marker);
}

void AddSpriteCommand::apply(WorldMap& map) { requireZone(map, zone).sprites.push_back(sprite); }

void AddSpriteCommand::revert(WorldMap& map) {
    std::vector<PlacedSprite>& sprites = requireZone(map, zone).sprites;
    if (sprites.empty()) {
        throw std::logic_error("AddSpriteCommand: no hay ningún sprite para sacar");
    }
    sprites.pop_back();
}

void RemoveSpriteCommand::apply(WorldMap& map) {
    std::vector<PlacedSprite>& sprites = requireZone(map, zone).sprites;
    sprites.erase(sprites.begin() + static_cast<std::ptrdiff_t>(index));
}

void RemoveSpriteCommand::revert(WorldMap& map) {
    std::vector<PlacedSprite>& sprites = requireZone(map, zone).sprites;
    sprites.insert(sprites.begin() + static_cast<std::ptrdiff_t>(index), sprite);
}

void ReplaceSpriteCommand::apply(WorldMap& map) {
    requireZone(map, zone).sprites.at(index) = after;
}

void ReplaceSpriteCommand::revert(WorldMap& map) {
    requireZone(map, zone).sprites.at(index) = before;
}
