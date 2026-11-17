#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <system_error>

#include "common/constants/model/DungeonLimits.h"
#include "common/map/MapSerializer.h"
#include "common/map/MapValidator.h"
#include "editor/controller/NewWorld.h"
#include "gtest/gtest.h"

namespace {

// La celda (x, y) está en el borde de la zona.
bool isBorder(const Zone& zone, int32_t x, int32_t y) {
    return x == 0 || y == 0 || x == zone.width - 1 || y == zone.height - 1;
}

// Las tres capas miden width * height y el borde está bloqueado y el interior libre.
void expectEmptyZoneWithBlockedBorder(const Zone& zone) {
    const auto cells = static_cast<std::size_t>(zone.width) * static_cast<std::size_t>(zone.height);
    EXPECT_EQ(zone.ground.cells.size(), cells);
    EXPECT_EQ(zone.objects.cells.size(), cells);
    EXPECT_EQ(zone.collision.cells.size(), cells);
    EXPECT_TRUE(zone.markers.empty());
    for (int32_t y = 0; y < zone.height; ++y) {
        for (int32_t x = 0; x < zone.width; ++x) {
            const std::size_t i = zone.index(x, y);
            EXPECT_EQ(zone.ground.cells[i], 0);
            EXPECT_EQ(zone.objects.cells[i], 0);
            EXPECT_EQ(zone.collision.cells[i], isBorder(zone, x, y) ? 1 : 0)
                    << "celda (" << x << ", " << y << ") de " << zone.name;
        }
    }
}

}  // namespace

TEST(NewWorldTest, HasTheNameItWasGiven) { EXPECT_EQ(createNewWorld("Mi mundo").name, "Mi mundo"); }

TEST(NewWorldTest, EveryZoneHasItsTypeAndName) {
    const WorldMap map = createNewWorld("Mundo");

    EXPECT_EQ(map.farm.type, MapZone::FARM);
    EXPECT_EQ(map.cabin.type, MapZone::CABIN);
    EXPECT_EQ(map.townMarket.type, MapZone::TOWN_MARKET);
    EXPECT_EQ(map.communityCenter.type, MapZone::COMMUNITY_CENTER);
    EXPECT_EQ(map.farm.name, "Granja");
    EXPECT_EQ(map.cabin.name, "Cabaña");
    EXPECT_EQ(map.townMarket.name, "Mercado");
    EXPECT_EQ(map.communityCenter.name, "Centro comunitario");
}

TEST(NewWorldTest, ZonesHaveTheAgreedSizes) {
    const WorldMap map = createNewWorld("Mundo");

    EXPECT_EQ(map.farm.width, 62);
    EXPECT_EQ(map.farm.height, 62);
    EXPECT_EQ(map.townMarket.width, 50);
    EXPECT_EQ(map.townMarket.height, 50);
    EXPECT_EQ(map.communityCenter.width, 38);
    EXPECT_EQ(map.communityCenter.height, 38);
    EXPECT_EQ(map.cabin.width, 16);  // más grande que las demás en proporción: hay que decorarla
    EXPECT_EQ(map.cabin.height, 12);
}

TEST(NewWorldTest, HasTenDungeonLevelsOfTheAgreedSize) {
    const WorldMap map = createNewWorld("Mundo");

    ASSERT_EQ(map.dungeon.size(), static_cast<std::size_t>(DUNGEON_MAX_LEVEL));
    for (std::size_t i = 0; i < map.dungeon.size(); ++i) {
        EXPECT_EQ(map.dungeon[i].type, MapZone::DUNGEON);
        EXPECT_EQ(map.dungeon[i].width, 31);
        EXPECT_EQ(map.dungeon[i].height, 31);
        EXPECT_EQ(map.dungeon[i].name, "Mazmorra nivel " + std::to_string(i + 1));
    }
}

TEST(NewWorldTest, EveryZoneIsEmptyWithABlockedBorder) {
    const WorldMap map = createNewWorld("Mundo");

    expectEmptyZoneWithBlockedBorder(map.farm);
    expectEmptyZoneWithBlockedBorder(map.cabin);
    expectEmptyZoneWithBlockedBorder(map.townMarket);
    expectEmptyZoneWithBlockedBorder(map.communityCenter);
    for (const Zone& level: map.dungeon) {
        expectEmptyZoneWithBlockedBorder(level);
    }
}

TEST(NewWorldTest, TheValidatorOnlyMissesTheMarkersTheUserHasToPlace) {
    const WorldMap map = createNewWorld("Mundo");

    const auto errors = MapValidator::validate(map, 4);

    // Faltan marcadores (puertas, camas, NPCs...), pero la estructura en sí está bien: ningún error
    // habla de capas, de tamaños ni de que falte una zona.
    EXPECT_FALSE(errors.empty());
    for (const std::string& error: errors) {
        EXPECT_EQ(error.find("capa"), std::string::npos) << error;
        EXPECT_EQ(error.find("10 niveles"), std::string::npos) << error;
        EXPECT_EQ(error.find("no existe"), std::string::npos) << error;
    }
}

TEST(NewWorldTest, CanBeSavedAndLoadedAgain) {
    const WorldMap map = createNewWorld("Mundo nuevo");
    const std::filesystem::path path = std::filesystem::temp_directory_path() / "new_world.toml";

    MapSerializer::save(map, path);
    const WorldMap reloaded = MapSerializer::load(path);
    std::error_code ignored;
    std::filesystem::remove(path, ignored);

    EXPECT_EQ(reloaded.name, "Mundo nuevo");
    EXPECT_EQ(reloaded.farm.collision.cells, map.farm.collision.cells);
    EXPECT_EQ(reloaded.dungeon.size(), map.dungeon.size());
}
