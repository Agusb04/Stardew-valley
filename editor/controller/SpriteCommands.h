#pragma once

#include <cstddef>

#include "editor/controller/Command.h"

// Agrega un objeto grande (sprite) al final de la lista de sprites de la zona.
// Para deshacerlo basta con sacar el último de la lista.
class AddSpriteCommand: public Command {
public:
    AddSpriteCommand(ZoneId zone, const PlacedSprite& sprite): zone(zone), sprite(sprite) {}

    void apply(WorldMap& map) override;
    void revert(WorldMap& map) override;
    ZoneId zoneId() const override { return zone; }

private:
    ZoneId zone;
    PlacedSprite sprite;
};

// Saca de la lista el objeto que está en la posición `index`. Guarda una copia para poder
// devolverlo exactamente a la misma posición al deshacer.
class RemoveSpriteCommand: public Command {
public:
    RemoveSpriteCommand(ZoneId zone, std::size_t index, const PlacedSprite& sprite):
            zone(zone), index(index), sprite(sprite) {}

    void apply(WorldMap& map) override;
    void revert(WorldMap& map) override;
    ZoneId zoneId() const override { return zone; }

private:
    ZoneId zone;
    std::size_t index;
    PlacedSprite sprite;
};

// Reemplaza el objeto de la posición `index` por otro (por ejemplo, el mismo en otro lugar). Al
// deshacer vuelve a poner el original.
class ReplaceSpriteCommand: public Command {
public:
    ReplaceSpriteCommand(ZoneId zone, std::size_t index, const PlacedSprite& before,
                         const PlacedSprite& after):
            zone(zone), index(index), before(before), after(after) {}

    void apply(WorldMap& map) override;
    void revert(WorldMap& map) override;
    ZoneId zoneId() const override { return zone; }

private:
    ZoneId zone;
    std::size_t index;
    PlacedSprite before;
    PlacedSprite after;
};
