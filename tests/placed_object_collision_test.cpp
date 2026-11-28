#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "common/constants/model/EntityType.h"
#include "common/constants/model/ItemId.h"
#include "gtest/gtest.h"
#include "server/model/community/communityCenter.h"
#include "server/model/farming/farm.h"
#include "server/model/items/itemFactory.h"
#include "server/model/map/gameMap.h"
#include "server/model/players/playerService.h"
#include "server/model/world/placedObjectService.h"
#include "server/model/world/worldObjectService.h"

namespace {

constexpr uint16_t PLAYER_ID = 1;
constexpr uint8_t DECORATION_TYPE = static_cast<uint8_t>(EntityType::DECORATION);
constexpr uint8_t CHEST_TYPE = static_cast<uint8_t>(EntityType::CHEST);
constexpr uint16_t CHAIR = static_cast<uint16_t>(ItemId::CHAIR);
constexpr uint16_t CHEST = static_cast<uint16_t>(ItemId::CHEST);
constexpr uint16_t STATUE = static_cast<uint16_t>(ItemId::STATUE);

Zone makeZone(MapZone type, std::vector<Marker> markers) {
    Zone zone{};
    zone.type = type;
    zone.width = 20;
    zone.height = 20;
    zone.ground.cells.resize(400);
    zone.objects.cells.resize(400);
    zone.collision.cells.resize(400);
    zone.collision.cells[zone.index(3, 3)] = 1;
    zone.markers = std::move(markers);
    return zone;
}

std::shared_ptr<const WorldMap> testMap() {
    auto world = std::make_shared<WorldMap>();
    world->zones = {
            makeZone(MapZone::FARM, {{MarkerType::DOOR, 1, 1, Destination{MapZone::CABIN, 0}, {}}}),
            makeZone(MapZone::CABIN, {{MarkerType::DOOR, 1, 1, Destination{MapZone::FARM, 0}, {}},
                                      {MarkerType::BED, 4, 4, {}, {}}}),
            makeZone(MapZone::COMMUNITY_CENTER, {{MarkerType::DOOR, 1, 1, {}, {}}}),
            makeZone(MapZone::DUNGEON_LAND, {{MarkerType::DOOR, 1, 1, {}, {}}}),
            makeZone(MapZone::PIERRE_SHOP, {{MarkerType::NPC, 1, 1, {}, NpcType::PIERRE}}),
            makeZone(MapZone::CLINT_SHOP, {{MarkerType::NPC, 1, 1, {}, NpcType::CLINT}}),
            makeZone(MapZone::MARNIE_SHOP, {{MarkerType::NPC, 1, 1, {}, NpcType::MARNIE}}),
            makeZone(MapZone::ROBIN_SHOP, {{MarkerType::NPC, 1, 1, {}, NpcType::ROBIN}}),
    };
    return world;
}

struct CollisionFixture {
    GameConfig config;
    GameMap map{testMap()};
    PlayerService players{config, map};
    WorldObjectService objects{players};
    Farm farm{config};
    PlacedObjectService placed{players, objects, map, farm};

    CollisionFixture() {
        players.setMovementBlocker([this](const MapPosition& from, const MapPosition& to) {
            return objects.blocksMovement(from, to);
        });
    }
};

MapPosition farmPosition(float x, float y) { return {{x, y}, MapZone::FARM, 0}; }

TEST(PlacedObjectCollisionTest, BlocksCrossingButNotOtherZonesOrWalkingBehind) {
    CollisionFixture fixture;
    fixture.objects.restore({{1, CHAIR, 8.5F, 8.5F, static_cast<uint8_t>(MapZone::FARM)},
                             {2, STATUE, 12.5F, 12.5F, static_cast<uint8_t>(MapZone::FARM)},
                             {1, CHEST, 8.5F, 8.5F, static_cast<uint8_t>(MapZone::CABIN)}});
    EXPECT_TRUE(
            fixture.objects.blocksMovement(farmPosition(6.5F, 8.5F), farmPosition(10.5F, 8.5F)));
    EXPECT_TRUE(
            fixture.objects.blocksMovement(farmPosition(10.5F, 11.0F), farmPosition(10.5F, 13.5F)));
    EXPECT_FALSE(
            fixture.objects.blocksMovement(farmPosition(10.5F, 11.0F), farmPosition(14.5F, 11.0F)));
    EXPECT_TRUE(fixture.objects.blocksMovement({{6.5F, 8.5F}, MapZone::CABIN, 0},
                                               {{10.5F, 8.5F}, MapZone::CABIN, 0}));
    EXPECT_FALSE(fixture.objects.blocksMovement({{6.5F, 8.5F}, MapZone::PIERRE_LAND, 0},
                                                {{10.5F, 8.5F}, MapZone::PIERRE_LAND, 0}));
    // Compatibilidad con guardados que tenían al jugador superpuesto con un mueble.
    EXPECT_FALSE(
            fixture.objects.blocksMovement(farmPosition(8.5F, 8.5F), farmPosition(9.5F, 8.5F)));
}

TEST(PlacedObjectCollisionTest, WalkAndRunRejectTheStepWithoutChangingPosition) {
    CollisionFixture fixture;
    ASSERT_TRUE(fixture.players.addPlayer(PLAYER_ID, "player", {}, 4));
    Player* player = fixture.players.getPlayer(PLAYER_ID);
    ASSERT_NE(player, nullptr);
    const MapPosition start = farmPosition(7.7F, 8.5F);
    player->setMapPosition(start);
    fixture.map.updatePlayerPosition(PLAYER_ID, start);
    fixture.objects.restore({{1, CHAIR, 8.5F, 8.5F, static_cast<uint8_t>(MapZone::FARM)}});
    EXPECT_FALSE(fixture.players.movePlayer(PLAYER_ID, 1.0F, 0.0F, 0.1F).moved);
    EXPECT_FALSE(fixture.players.movePlayerByCommand(PLAYER_ID, 1.0F, 0.0F, true).moved);
    EXPECT_EQ(player->getMapPosition(), start);
    EXPECT_EQ(fixture.map.getAllPlayerPositions().at(PLAYER_ID), start);
    EXPECT_TRUE(fixture.players.movePlayer(PLAYER_ID, -1.0F, 0.0F, 0.1F).moved);
}

TEST(PlacedObjectCollisionTest, PlacementMoveAndPickupRespectOccupancy) {
    CollisionFixture fixture;
    ASSERT_TRUE(fixture.players.addPlayer(PLAYER_ID, "player", {}, 4));
    Player* player = fixture.players.getPlayer(PLAYER_ID);
    ASSERT_NE(player, nullptr);
    player->setMapPosition(farmPosition(6.5F, 8.5F));
    const auto chairItem = ItemFactory::createFromCatalog(CHAIR);
    const auto chestItem = ItemFactory::createFromCatalog(CHEST);
    ASSERT_TRUE(chairItem.has_value());
    ASSERT_TRUE(chestItem.has_value());
    ASSERT_TRUE(player->addItem({*chairItem, 2}));
    ASSERT_TRUE(player->addItem({*chestItem, 2}));
    // Cuatro herramientas iniciales: las dos pilas nuevas ocupan los slots 4 y 5.
    ASSERT_FALSE(fixture.placed.place(PLAYER_ID, 4, {6, 8}));
    ASSERT_FALSE(fixture.placed.place(PLAYER_ID, 4, {3, 3}));
    ASSERT_FALSE(fixture.placed.place(PLAYER_ID, 4, {1, 3}));
    ASSERT_TRUE(fixture.placed.place(PLAYER_ID, 4, {8, 8}));
    EXPECT_EQ(fixture.objects.getDecorations().front().position, (Position{8.5F, 8.5F}));
    EXPECT_FALSE(fixture.placed.place(PLAYER_ID, 5, {8, 8}));
    ASSERT_TRUE(fixture.placed.place(PLAYER_ID, 5, {10, 8}));
    const uint16_t decorationId = fixture.objects.getDecorations().front().id;
    const uint16_t chestId = fixture.objects.getChests().front().getId();
    EXPECT_FALSE(fixture.placed.move(PLAYER_ID, decorationId, DECORATION_TYPE, {10, 8}));
    EXPECT_FALSE(fixture.placed.move(PLAYER_ID, chestId, CHEST_TYPE, {8, 8}));
    EXPECT_FALSE(fixture.placed.move(PLAYER_ID, decorationId, DECORATION_TYPE, {6, 8}));
    ASSERT_TRUE(fixture.placed.move(PLAYER_ID, decorationId, DECORATION_TYPE, {8, 10}));
    EXPECT_FALSE(
            fixture.objects.blocksMovement(farmPosition(7.5F, 8.5F), farmPosition(9.5F, 8.5F)));
    EXPECT_TRUE(
            fixture.objects.blocksMovement(farmPosition(7.5F, 10.5F), farmPosition(9.5F, 10.5F)));
    ASSERT_TRUE(fixture.placed.pickup(PLAYER_ID, decorationId, DECORATION_TYPE));
    EXPECT_FALSE(
            fixture.objects.blocksMovement(farmPosition(7.5F, 10.5F), farmPosition(9.5F, 10.5F)));
    EXPECT_EQ(player->totalOf(*chairItem), 2u);
}

TEST(BundleSelectionTest, SnapshotExposesActualRequirementsAndDonationProgress) {
    CommunityConfig config;
    config.crops = {{ItemId::STRAWBERRY, 3, QualityLevel::INCREDIBLE},
                    {ItemId::POTATO, 2, QualityLevel::BASE}};
    config.metals = {{ItemId::COAL, 10, QualityLevel::BASE}};
    config.animal_products = {{ItemId::EGG, 10, QualityLevel::BASE}};
    config.money_required = 10000;
    CommunityCenter center(config);
    EXPECT_FALSE(center.donateItem(BundleId::CROPS, ItemId::STRAWBERRY, QualityLevel::EXCELLENT, 1)
                         .accepted);
    EXPECT_TRUE(center.donateItem(BundleId::CROPS, ItemId::STRAWBERRY, QualityLevel::PERFECT, 2)
                        .accepted);
    const CommunityCenterDTO snapshot = center.toDTO();
    ASSERT_EQ(snapshot.bundles.size(), static_cast<std::size_t>(BUNDLE_COUNT));
    const BundleProgressDTO& crops = snapshot.bundles.front();
    EXPECT_EQ(crops.progress, 2u);
    EXPECT_EQ(crops.required, 5u);
    ASSERT_EQ(crops.requirements.size(), 2u);
    EXPECT_EQ(crops.requirements[0].itemId, static_cast<uint16_t>(ItemId::STRAWBERRY));
    EXPECT_EQ(crops.requirements[0].minimumQuality, static_cast<uint8_t>(QualityLevel::INCREDIBLE));
    EXPECT_EQ(crops.requirements[0].donated, 2);
    EXPECT_EQ(crops.requirements[0].required, 3);
    EXPECT_EQ(crops.requirements[1].donated, 0);
    EXPECT_TRUE(snapshot.bundles[static_cast<uint8_t>(BundleId::COMBAT)].requirements.empty());
}

}  // namespace
