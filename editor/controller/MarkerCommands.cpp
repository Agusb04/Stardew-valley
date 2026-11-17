#include "editor/controller/MarkerCommands.h"

#include <stdexcept>
#include <vector>

namespace {

// Devuelve la lista de marcadores de la zona, o falla si la zona no existe.
std::vector<Marker>& markersOf(WorldMap& map, const ZoneId& id) {
    Zone* zone = map.findZone(id.zone, id.level);
    if (zone == nullptr) {
        throw std::logic_error("Comando de marcador: la zona no existe en el mapa");
    }
    return zone->markers;
}

}  // namespace

void PlaceMarkerCommand::apply(WorldMap& map) { markersOf(map, zone).push_back(marker); }

void PlaceMarkerCommand::revert(WorldMap& map) {
    std::vector<Marker>& markers = markersOf(map, zone);
    if (markers.empty()) {
        throw std::logic_error("PlaceMarkerCommand: no hay ningún marcador para sacar");
    }
    markers.pop_back();
}

void RemoveMarkerCommand::apply(WorldMap& map) {
    std::vector<Marker>& markers = markersOf(map, zone);
    markers.erase(markers.begin() + static_cast<std::ptrdiff_t>(index));
}

void RemoveMarkerCommand::revert(WorldMap& map) {
    std::vector<Marker>& markers = markersOf(map, zone);
    markers.insert(markers.begin() + static_cast<std::ptrdiff_t>(index), marker);
}
