#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include "common/constants/model/ItemId.h"
#include "gtest/gtest.h"
#include "server/constants/model/TileGrid.h"
#include "server/model/gameWorld.h"
#include "server/model/items/itemFactory.h"
#include "tests/test_config.h"

namespace {

constexpr uint16_t PLAYER_ID = 1;
constexpr ItemId DROPPABLE_ITEMS[] = {ItemId::COAL,
                                      ItemId::LAPIS,
                                      ItemId::SILVER,
                                      ItemId::GOLD,
                                      ItemId::STRAWBERRY,
                                      ItemId::GREEN_ONION,
                                      ItemId::POTATO,
                                      ItemId::PUMPKIN,
                                      ItemId::STRAWBERRY_SEED,
                                      ItemId::GREEN_ONION_SEED,
                                      ItemId::POTATO_SEED,
                                      ItemId::PUMPKIN_SEED,
                                      ItemId::MILK,
                                      ItemId::EGG,
                                      ItemId::COW,
                                      ItemId::CHICKEN,
                                      ItemId::CHEST,
                                      ItemId::CHAIR,
                                      ItemId::CRATE,
                                      ItemId::BARREL,
                                      ItemId::WELL,
                                      ItemId::PAINTING,
                                      ItemId::STATUE,
                                      ItemId::BOX,
                                      ItemId::SWORD_BARREL,
                                      ItemId::WATER_BARREL,
                                      ItemId::FLOWERS,
                                      ItemId::TALL_FLOWERS,
                                      ItemId::LARGE_PAINTING,
                                      ItemId::BEAM,
                                      ItemId::FENCE};

// Busca dos celdas contiguas transitables sin depender de coordenadas fijas del editor.
std::optional<MapPosition> pickupPosition(const GameMap& map, const Zone& zone, uint8_t level,
                                          bool frontWalkable = true) {
    for (int32_t y = 0; y < zone.height; ++y) {
        for (int32_t x = 0; x + 1 < zone.width; ++x) {
            const Position position{static_cast<float>(x) + 0.5F, static_cast<float>(y) + 0.5F};
            const MapPosition here{position, zone.type, level};
            const MapPosition front{TileGrid::adjacent(position, Direction::RIGHT), zone.type,
                                    level};
            if (map.isPositionWalkable(here) && map.isPositionWalkable(front) == frontWalkable) {
                return here;
            }
        }
    }
    return std::nullopt;
}

std::optional<uint8_t> slotFor(const Player& player, uint16_t itemId) {
    for (uint8_t i = 0; i < INVENTORY_CAPACITY; ++i) {
        const auto stack = player.getInventorySlot(i);
        if (stack.has_value() && stack->item.id == itemId) {
            return i;
        }
    }
    return std::nullopt;
}

void checkPickup(GameWorld& world, const Zone& zone, uint8_t level, ItemId itemId,
                 bool frontWalkable = true) {
    SCOPED_TRACE(zone.name + " / " + std::to_string(level) + " / " +
                 std::to_string(static_cast<uint16_t>(itemId)));
    const auto here = pickupPosition(world.getGameMap(), zone, level, frontWalkable);
    ASSERT_TRUE(here.has_value());
    ASSERT_TRUE(world.changePlayerZone(PLAYER_ID, *here));
    ASSERT_TRUE(world.faceDirection(PLAYER_ID, Direction::RIGHT));
    Player* player = world.getPlayer(PLAYER_ID);
    ASSERT_NE(player, nullptr);
    const auto quality = itemId == ItemId::STRAWBERRY ? QualityLevel::PERFECT : QualityLevel::BASE;
    const auto item = ItemFactory::createFromCatalog(static_cast<uint16_t>(itemId), quality);
    ASSERT_TRUE(item.has_value());
    ASSERT_TRUE(player->addItem(ItemStack{*item, 3}));
    const auto slot = slotFor(*player, item->id);
    ASSERT_TRUE(slot.has_value());
    const auto before = player->totalOf(*item);
    ASSERT_TRUE(world.dropItem(PLAYER_ID, *slot, 3));
    EXPECT_EQ(player->totalOf(*item), before - 3);
    ASSERT_EQ(world.getGroundItems().size(), 1u);
    EXPECT_EQ(world.getGroundItems().front().position.zone, zone.type);
    EXPECT_EQ(world.getGroundItems().front().position.dungeonLevel, level);
    EXPECT_EQ(world.getGroundItems().front().stack.item.id, item->id);
    EXPECT_EQ(world.getGroundItems().front().stack.item.quality, quality);
    EXPECT_EQ(world.getGroundItems().front().stack.quantity, 3);
    const Snapshot snapshot = world.makeSnapshot();
    ASSERT_EQ(snapshot.items.size(), 1u);
    EXPECT_EQ(snapshot.items.front().item.itemId, item->id);
    EXPECT_EQ(snapshot.items.front().item.quality, static_cast<uint8_t>(quality));
    EXPECT_EQ(snapshot.items.front().item.count, 3);

    ASSERT_TRUE(world.collectAnimalProduct(PLAYER_ID));
    EXPECT_EQ(player->totalOf(*item), before);
    EXPECT_TRUE(world.getGroundItems().empty());
    EXPECT_FALSE(world.collectAnimalProduct(PLAYER_ID));
    EXPECT_EQ(player->totalOf(*item), before);
    ASSERT_TRUE(player->removeQuantity(*item, 3));
}

}  // namespace

TEST(GroundItemPickupTest, DroppedItemsCanBeCollectedInEveryMapZoneAndDungeonLevel) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(PLAYER_ID, "collector"));
    const WorldMap& map = world.getGameMap().getWorld();
    for (const ItemId itemId: DROPPABLE_ITEMS) {
        for (const Zone& zone: map.zones) {
            ASSERT_NO_FATAL_FAILURE(checkPickup(world, zone, 0, itemId));
        }
        for (std::size_t i = 0; i < map.dungeon.size(); ++i) {
            ASSERT_NO_FATAL_FAILURE(
                    checkPickup(world, map.dungeon[i], static_cast<uint8_t>(i + 1), itemId));
        }
    }
}

TEST(GroundItemPickupTest, CanCollectItemDroppedAtPlayersFeet) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(PLAYER_ID, "collector"));
    const Zone* zone = world.getGameMap().getWorld().findZone(MapZone::CABIN, 0);
    ASSERT_NE(zone, nullptr);
    ASSERT_NO_FATAL_FAILURE(checkPickup(world, *zone, 0, ItemId::CHEST, false));
}

TEST(GroundItemPickupTest, ItemRemainsOnGroundWhenInventoryIsFull) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(PLAYER_ID, "collector"));
    const Zone* zone = world.getGameMap().getWorld().findZone(MapZone::CABIN, 0);
    ASSERT_NE(zone, nullptr);
    const auto here = pickupPosition(world.getGameMap(), *zone, 0);
    ASSERT_TRUE(here.has_value());
    ASSERT_TRUE(world.changePlayerZone(PLAYER_ID, *here));
    ASSERT_TRUE(world.faceDirection(PLAYER_ID, Direction::RIGHT));
    Player* player = world.getPlayer(PLAYER_ID);
    ASSERT_NE(player, nullptr);
    const auto item = ItemFactory::createFromCatalog(static_cast<uint16_t>(ItemId::COAL));
    ASSERT_TRUE(item.has_value());
    ASSERT_TRUE(player->addItem(ItemStack{*item, 3}));
    const auto slot = slotFor(*player, item->id);
    ASSERT_TRUE(slot.has_value());
    ASSERT_TRUE(world.dropItem(PLAYER_ID, *slot, 3));
    ASSERT_TRUE(player->addQuantity(*item, player->spaceFor(*item)));
    const auto fullCount = player->totalOf(*item);
    const MapPosition droppedPosition = world.getGroundItems().front().position;
    EXPECT_FALSE(world.collectAnimalProduct(PLAYER_ID));
    EXPECT_EQ(player->totalOf(*item), fullCount);
    ASSERT_EQ(world.getGroundItems().size(), 1u);
    EXPECT_EQ(world.getGroundItems().front().stack.quantity, 3);
    EXPECT_TRUE(world.getGroundItems().front().position == droppedPosition);
    ASSERT_TRUE(player->removeQuantity(*item, 3));
    EXPECT_TRUE(world.collectAnimalProduct(PLAYER_ID));
    EXPECT_EQ(player->totalOf(*item), fullCount);
    EXPECT_TRUE(world.getGroundItems().empty());
}
