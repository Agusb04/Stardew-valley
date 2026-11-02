#include <cstdint>

#include "common/constants/model/ItemType.h"
#include "common/constants/model/Position.h"
#include "common/constants/model/QualityLevel.h"
#include "gtest/gtest.h"
#include "server/model/entities/chest.h"
#include "server/model/entities/inventory.h"

namespace {

constexpr uint16_t TEST_ITEM_ID = 201;
constexpr uint16_t OTHER_ITEM_ID = 202;
constexpr uint16_t TOOL_ITEM_ID = 1;

Item makeItem(uint16_t itemId, bool isTool = false) {
    return Item{itemId, "Test item", ItemType::CROP, isTool, QualityLevel::BASE};
}

ItemStack makeStack(uint16_t itemId, uint8_t quantity) {
    return ItemStack{makeItem(itemId), quantity};
}

ItemStack makeTool(uint16_t itemId) {
    return ItemStack{Item{itemId, "Test tool", ItemType::TOOL_PICKAXE, true, QualityLevel::BASE},
                     1};
}

}  // namespace

TEST(InventoryChestTest, AddItem_AtomicAllOrNothing) {
    Inventory inventory;
    constexpr uint8_t FULL_SLOTS = INVENTORY_CAPACITY - 1;

    for (uint8_t i = 0; i < FULL_SLOTS; ++i) {
        ASSERT_TRUE(inventory.addItem(makeStack(TEST_ITEM_ID, ItemStack::MAX_STACK)));
    }

    const ItemStack stackThatDoesNotFit{makeItem(OTHER_ITEM_ID), ItemStack::MAX_STACK + 1};

    EXPECT_FALSE(inventory.canAdd(stackThatDoesNotFit));
    EXPECT_FALSE(inventory.addItem(stackThatDoesNotFit));
    EXPECT_EQ(inventory.countItem(OTHER_ITEM_ID), 0u);
}

TEST(InventoryChestTest, RemoveItemById_Atomic) {
    Inventory inventory;
    constexpr uint8_t INITIAL_QUANTITY = 30;
    constexpr uint8_t REMOVE_QUANTITY = 20;
    constexpr uint8_t REMAINING_QUANTITY = INITIAL_QUANTITY - REMOVE_QUANTITY;
    constexpr uint8_t EXCESS_QUANTITY = REMAINING_QUANTITY + 1;

    ASSERT_TRUE(inventory.addItem(makeStack(TEST_ITEM_ID, INITIAL_QUANTITY)));

    EXPECT_TRUE(inventory.removeItemById(makeStack(TEST_ITEM_ID, REMOVE_QUANTITY)));
    EXPECT_EQ(inventory.countItem(TEST_ITEM_ID), REMAINING_QUANTITY);

    EXPECT_FALSE(inventory.removeItemById(makeStack(TEST_ITEM_ID, EXCESS_QUANTITY)));
    EXPECT_EQ(inventory.countItem(TEST_ITEM_ID), REMAINING_QUANTITY);
}

TEST(InventoryChestTest, ProtectedItems_CannotRemoveTools) {
    Inventory inventory;

    ASSERT_TRUE(inventory.addItem(makeTool(TOOL_ITEM_ID)));
    ASSERT_TRUE(inventory.isTool(0));

    EXPECT_FALSE(inventory.removeItem(0, 1));
    ASSERT_TRUE(inventory.getSlot(0).has_value());
    EXPECT_TRUE(inventory.isTool(0));
}

TEST(InventoryChestTest, Chest_CapacityAndStack) {
    Chest chest(1, Position{0.0f, 0.0f});
    constexpr uint8_t CHEST_CAPACITY = 30;
    constexpr uint8_t REMAINING_SLOTS = CHEST_CAPACITY - 1;

    EXPECT_EQ(chest.getCapacity(), CHEST_CAPACITY);

    ASSERT_TRUE(chest.addItem(makeStack(TEST_ITEM_ID, 30)));
    ASSERT_TRUE(chest.addItem(makeStack(TEST_ITEM_ID, 20)));
    ASSERT_TRUE(chest.getSlot(0).has_value());
    EXPECT_EQ(chest.getSlot(0)->quantity, ItemStack::MAX_STACK);

    for (uint8_t i = 0; i < REMAINING_SLOTS; ++i) {
        ASSERT_TRUE(chest.addItem(makeStack(TEST_ITEM_ID, ItemStack::MAX_STACK)));
    }

    EXPECT_EQ(chest.countItem(TEST_ITEM_ID),
              static_cast<uint32_t>(CHEST_CAPACITY) * ItemStack::MAX_STACK);
    EXPECT_FALSE(chest.canAdd(makeStack(TEST_ITEM_ID, 1)));
    EXPECT_FALSE(chest.addItem(makeStack(TEST_ITEM_ID, 1)));
}
