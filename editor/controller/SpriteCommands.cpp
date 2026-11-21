#include "editor/controller/SpriteCommands.h"

#include <stdexcept>
#include <vector>

namespace {

// Devuelve la lista de sprites de la zona, o falla si la zona no existe.
std::vector<PlacedSprite>& spritesOf(WorldMap& map, const ZoneId& id) {
    Zone* zone = map.findZone(id.zone, id.level);
    if (zone == nullptr) {
        throw std::logic_error("Comando de sprite: la zona no existe en el mapa");
    }
    return zone->sprites;
}

}  // namespace

void AddSpriteCommand::apply(WorldMap& map) { spritesOf(map, zone).push_back(sprite); }

void AddSpriteCommand::revert(WorldMap& map) {
    std::vector<PlacedSprite>& sprites = spritesOf(map, zone);
    if (sprites.empty()) {
        throw std::logic_error("AddSpriteCommand: no hay ningún sprite para sacar");
    }
    sprites.pop_back();
}

void RemoveSpriteCommand::apply(WorldMap& map) {
    std::vector<PlacedSprite>& sprites = spritesOf(map, zone);
    sprites.erase(sprites.begin() + static_cast<std::ptrdiff_t>(index));
}

void RemoveSpriteCommand::revert(WorldMap& map) {
    std::vector<PlacedSprite>& sprites = spritesOf(map, zone);
    sprites.insert(sprites.begin() + static_cast<std::ptrdiff_t>(index), sprite);
}

void ReplaceSpriteCommand::apply(WorldMap& map) { spritesOf(map, zone).at(index) = after; }

void ReplaceSpriteCommand::revert(WorldMap& map) { spritesOf(map, zone).at(index) = before; }
