#include <algorithm>
#include <cstdint>
#include <optional>

#include "common/constants/model/EntityType.h"
#include "common/items/ItemId.h"
#include "gtest/gtest.h"
#include "server/model/gameWorld.h"
#include "server/model/items/itemFactory.h"
#include "server/persistence/SaveCodec.h"
#include "tests/test_config.h"

namespace {

uint8_t slotWith(Player* player, uint16_t itemId) {
    for (uint8_t slot = 0; slot < 9; ++slot) {
        const auto stack = player->getInventorySlot(slot);
        if (stack.has_value() && stack->item.id == itemId) {
            return slot;
        }
    }
    return 255;
}

}  // namespace

TEST(ChestTest, DepositAndWithdrawMoveItemsBetweenPlayerAndChest) {
    const GameConfig config;
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "alice"));
    Player* player = world.getPlayer(1);
    const auto chestItem = ItemFactory::createFromCatalog(static_cast<uint16_t>(ItemId::CHEST));
    ASSERT_TRUE(chestItem.has_value());
    ASSERT_TRUE(player->addItem(ItemStack{*chestItem, 5}));
    const uint8_t slot = slotWith(player, static_cast<uint16_t>(ItemId::CHEST));
    ASSERT_NE(slot, 255);
    const uint16_t chestId = world.addChest({10.0F, 10.0F});

    ASSERT_TRUE(world.interactWithChest(1, chestId, slot, 0, 3, true));
    ASSERT_TRUE(player->getInventorySlot(slot).has_value());
    EXPECT_EQ(player->getInventorySlot(slot)->quantity, 2);
    ASSERT_TRUE(world.getChests()[0].getSlot(0).has_value());
    EXPECT_EQ(world.getChests()[0].getSlot(0)->quantity, 3);

    ASSERT_TRUE(world.interactWithChest(1, chestId, slot, 0, 3, false));
    ASSERT_TRUE(player->getInventorySlot(slot).has_value());
    EXPECT_EQ(player->getInventorySlot(slot)->quantity, 5);
    EXPECT_FALSE(world.getChests()[0].getSlot(0).has_value());
}

TEST(ChestTest, UnknownChestAndEmptySlotAreRejected) {
    const GameConfig config;
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "alice"));

    EXPECT_FALSE(world.interactWithChest(1, 999, 0, 0, 1, true));
    const uint16_t chestId = world.addChest({10.0F, 10.0F});
    EXPECT_FALSE(world.interactWithChest(1, chestId, 0, 0, 1, true));
}

TEST(DecorationTest, PlacingAConsumesTheItemAndAddsItToTheWorld) {
    const GameConfig config;
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "alice"));
    Player* player = world.getPlayer(1);
    const auto chair = ItemFactory::createFromCatalog(static_cast<uint16_t>(ItemId::CHAIR));
    ASSERT_TRUE(chair.has_value());
    ASSERT_TRUE(player->addItem(ItemStack{*chair, 2}));
    const uint8_t slot = slotWith(player, static_cast<uint16_t>(ItemId::CHAIR));
    ASSERT_NE(slot, 255);

    ASSERT_TRUE(world.placeDecoration(1, slot, {10.0F, 10.0F}));

    ASSERT_EQ(world.getDecorations().size(), 1);
    EXPECT_EQ(world.getDecorations()[0].itemId, static_cast<uint16_t>(ItemId::CHAIR));
    EXPECT_EQ(player->getInventorySlot(slot)->quantity, 1);
}

TEST(WorldObjectsTest, ChestsAndDecorationsAreIncludedInTheSnapshot) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "alice"));
    world.addChest({10.0F, 10.0F});
    const auto chair = ItemFactory::createFromCatalog(static_cast<uint16_t>(ItemId::CHAIR));
    ASSERT_TRUE(chair.has_value());
    ASSERT_TRUE(world.getPlayer(1)->addItem(ItemStack{*chair, 1}));
    ASSERT_TRUE(world.placeDecoration(
            1, slotWith(world.getPlayer(1), static_cast<uint16_t>(ItemId::CHAIR)), {20.0F, 20.0F}));

    const Snapshot snapshot = world.makeSnapshot();
    const auto count = [&snapshot](uint8_t type) {
        return std::count_if(snapshot.entities.begin(), snapshot.entities.end(),
                             [type](const EntityDTO& entity) { return entity.entityType == type; });
    };
    EXPECT_EQ(count(static_cast<uint8_t>(EntityType::CHEST)), 1);
    EXPECT_EQ(count(static_cast<uint8_t>(EntityType::DECORATION)), 1);
}

TEST(WorldObjectsTest, PlacedObjectsSurviveASaveRoundTrip) {
    SaveData save;
    save.placedObjects.push_back(
            PlacedObjectSave{1, static_cast<uint16_t>(ItemId::CHEST), 10.0F, 20.0F});
    save.placedObjects.push_back(
            PlacedObjectSave{2, static_cast<uint16_t>(ItemId::CHAIR), 30.0F, 40.0F});

    const SaveData decoded = SaveCodec::decode(SaveCodec::encode(save));

    ASSERT_EQ(decoded.placedObjects.size(), 2);
    EXPECT_EQ(decoded.placedObjects[0], save.placedObjects[0]);
    EXPECT_EQ(decoded.placedObjects[1], save.placedObjects[1]);
}

TEST(DecorationTest, ToolsCannotBePlacedAsDecorations) {
    const GameConfig config;
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "alice"));
    Player* player = world.getPlayer(1);
    const uint8_t slot = slotWith(player, static_cast<uint16_t>(ItemId::PICKAXE));
    ASSERT_NE(slot, 255);

    EXPECT_FALSE(world.placeDecoration(1, slot, {10.0F, 10.0F}));
    EXPECT_TRUE(world.getDecorations().empty());
}
