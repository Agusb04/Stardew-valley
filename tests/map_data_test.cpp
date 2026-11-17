#include <cstdint>
#include <optional>

#include "common/constants/model/MapZone.h"
#include "common/map/MapData.h"
#include "gtest/gtest.h"

namespace {

// Zona de prueba con las tres capas ya dimensionadas (width * height celdas, todas en 0).
Zone makeZone(MapZone type, int32_t width, int32_t height) {
    Zone zone{};
    zone.type = type;
    zone.width = width;
    zone.height = height;
    const auto cellCount = static_cast<size_t>(width) * static_cast<size_t>(height);
    zone.ground.cells.assign(cellCount, 0);
    zone.objects.cells.assign(cellCount, 0);
    zone.collision.cells.assign(cellCount, 0);
    return zone;
}

}  // namespace

TEST(MapDataTest, IndexOfCellInFiveByFourZone) {
    const Zone zone = makeZone(MapZone::FARM, 5, 4);

    EXPECT_EQ(zone.index(0, 0), 0u);
    EXPECT_EQ(zone.index(3, 2), 13u);  // 2 * 5 + 3
    EXPECT_EQ(zone.index(4, 3), 19u);  // última celda de 20
}

TEST(MapDataTest, AllLayersShareTheZoneSize) {
    const Zone zone = makeZone(MapZone::TOWN_MARKET, 5, 4);

    EXPECT_EQ(zone.ground.cells.size(), 20u);
    EXPECT_EQ(zone.objects.cells.size(), 20u);
    EXPECT_EQ(zone.collision.cells.size(), 20u);
}

TEST(MapDataTest, WritingACellDoesNotTouchItsNeighbours) {
    Zone zone = makeZone(MapZone::FARM, 5, 4);

    zone.collision.cells[zone.index(3, 2)] = 1;

    EXPECT_EQ(zone.collision.cells[zone.index(3, 2)], 1);
    EXPECT_EQ(zone.collision.cells[zone.index(2, 2)], 0);
    EXPECT_EQ(zone.collision.cells[zone.index(3, 1)], 0);
    EXPECT_EQ(zone.ground.cells[zone.index(3, 2)], 0);  // otra capa, sin cambios
}

TEST(MapDataTest, MarkerWithoutDestinationIsEmpty) {
    const Marker bed{MarkerType::BED, 2, 3, std::nullopt, std::nullopt};

    EXPECT_FALSE(bed.destination.has_value());
}

TEST(MapDataTest, MarkerWithoutNpcIsEmpty) {
    const Marker bed{MarkerType::BED, 2, 3, std::nullopt, std::nullopt};

    EXPECT_FALSE(bed.npc.has_value());
}

TEST(MapDataTest, AZoneStartsWithoutSprites) {
    const Zone zone = makeZone(MapZone::FARM, 4, 4);

    EXPECT_TRUE(zone.sprites.empty());
}

TEST(MapDataTest, APlacedSpriteKeepsItsIdPositionAndSize) {
    const PlacedSprite tree{"tree_a_1", 5, 6, 2, 3};

    EXPECT_EQ(tree.sprite, "tree_a_1");
    EXPECT_EQ(tree.x, 5);
    EXPECT_EQ(tree.y, 6);
    EXPECT_EQ(tree.width, 2);
    EXPECT_EQ(tree.height, 3);
}

TEST(MapDataTest, DestinationLevelDefaultsToZero) {
    const Destination toFarm{
            MapZone::FARM};  // solo se da la zona: el nivel queda en su valor por defecto

    EXPECT_EQ(toFarm.level, 0);
}

TEST(MapDataTest, DungeonLevelNIsAtPositionNMinusOne) {
    WorldMap world{};
    world.dungeon.push_back(makeZone(MapZone::DUNGEON, 4, 4));
    world.dungeon.push_back(makeZone(MapZone::DUNGEON, 6, 6));

    Marker stairs{};
    stairs.type = MarkerType::STAIRS;
    stairs.x = 1;
    stairs.y = 1;
    stairs.destination = Destination{MapZone::DUNGEON, 2};  // los niveles empiezan en 1
    world.dungeon[0].markers.push_back(stairs);

    const Destination target = *world.dungeon[0].markers[0].destination;
    EXPECT_EQ(world.dungeon[static_cast<size_t>(target.level) - 1].width, 6);
}
