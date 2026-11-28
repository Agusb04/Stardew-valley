#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "editor/controller/Command.h"

struct CellChange {
    std::size_t index;
    uint16_t before;
    uint16_t after;
};

class CellCommand: public Command {
public:
    CellCommand(ZoneId zone, LayerId layer, std::vector<CellChange> changes):
            zone(zone), layer(layer), changes(std::move(changes)) {}

    void apply(WorldMap& map) override;
    void revert(WorldMap& map) override;
    ZoneId zoneId() const override { return zone; }

private:
    Layer& findLayer(WorldMap& map) const;

    ZoneId zone;
    LayerId layer;
    std::vector<CellChange> changes;
};

class CompositeCommand: public Command {
public:
    explicit CompositeCommand(std::vector<std::unique_ptr<Command>> commands):
            commands(std::move(commands)) {}

    void apply(WorldMap& map) override;
    void revert(WorldMap& map) override;
    ZoneId zoneId() const override { return commands.front()->zoneId(); }

private:
    std::vector<std::unique_ptr<Command>> commands;
};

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
