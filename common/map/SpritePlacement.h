#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "common/map/MapData.h"
#include "common/map/SpriteCatalog.h"

struct SpriteFootprint {
    int32_t left;
    int32_t top;
    int32_t width;
    int32_t height;
};

SpriteFootprint footprintFromBottomLeft(const SpriteDefinition& sprite, int32_t cellX,
                                        int32_t cellY);

SpriteFootprint collisionFootprint(const SpriteDefinition& sprite,
                                   const SpriteFootprint& footprint);

std::pair<int32_t, int32_t> flameTargetCell(const SpriteDefinition& sprite, int32_t left,
                                            int32_t top);

struct SpriteMarkerCell {
    MarkerType type;
    int32_t x;
    int32_t y;
};

std::vector<SpriteMarkerCell> spriteMarkerCells(const SpriteDefinition& sprite,
                                                const SpriteFootprint& footprint);

bool markerHasSprite(const Zone& zone, const Marker& marker);

bool spritesOverlap(const PlacedSprite& a, const PlacedSprite& b);

std::optional<std::size_t> spriteIndexAt(const Zone& zone, int32_t x, int32_t y);

std::optional<std::string> placementProblem(const Zone& zone, const SpriteDefinition& sprite,
                                            int32_t left, int32_t top,
                                            std::optional<std::size_t> ignore);
