#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "common/map/SpritePlacement.h"
#include "editor/controller/Command.h"

class ToolHandler {
public:
    virtual ~ToolHandler() = default;

    virtual std::unique_ptr<Command> use(const WorldMap& map, const ZoneId& zone, int32_t x,
                                         int32_t y) const = 0;
};

class PaintHandler: public ToolHandler {
public:
    PaintHandler(LayerId layer, uint16_t value): layer(layer), value(value) {}

    std::unique_ptr<Command> use(const WorldMap& map, const ZoneId& zone, int32_t x,
                                 int32_t y) const override;

private:
    LayerId layer;
    uint16_t value;
};

class FillHandler: public ToolHandler {
public:
    FillHandler(LayerId layer, uint16_t value): layer(layer), value(value) {}

    std::unique_ptr<Command> use(const WorldMap& map, const ZoneId& zone, int32_t x,
                                 int32_t y) const override;

private:
    LayerId layer;
    uint16_t value;
};

class RemoveMarkerHandler: public ToolHandler {
public:
    std::unique_ptr<Command> use(const WorldMap& map, const ZoneId& zone, int32_t x,
                                 int32_t y) const override;
};

class PlaceSpriteHandler: public ToolHandler {
public:
    explicit PlaceSpriteHandler(std::string spriteId,
                                std::optional<Destination> destination = std::nullopt):
            spriteId(std::move(spriteId)), destination(destination) {}

    std::unique_ptr<Command> use(const WorldMap& map, const ZoneId& zone, int32_t x,
                                 int32_t y) const override;

private:
    std::string spriteId;
    std::optional<Destination> destination;
};

class MoveSpriteHandler: public ToolHandler {
public:
    explicit MoveSpriteHandler(std::size_t spriteIndex): spriteIndex(spriteIndex) {}

    std::unique_ptr<Command> use(const WorldMap& map, const ZoneId& zone, int32_t x,
                                 int32_t y) const override;

private:
    std::size_t spriteIndex;
};

class RemoveSpriteHandler: public ToolHandler {
public:
    std::unique_ptr<Command> use(const WorldMap& map, const ZoneId& zone, int32_t x,
                                 int32_t y) const override;
};
