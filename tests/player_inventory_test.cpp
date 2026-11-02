#include <cstdint>
#include <limits>

#include "common/constants/model/ItemType.h"
#include "common/constants/model/Position.h"
#include "common/constants/model/QualityLevel.h"
#include "gtest/gtest.h"
#include "server/model/entities/player.h"

namespace {

constexpr uint16_t TEST_PLAYER_ID = 1;
constexpr uint16_t TEST_ITEM_ID = 201;

Player makePlayer(uint32_t goldenCoins = 0) {
    const PlayerConfig config;
    return Player(TEST_PLAYER_ID, "tester", Position{0.0f, 0.0f}, goldenCoins, config);
}

ItemStack makeStack(uint16_t itemId, uint8_t quantity, QualityLevel quality = QualityLevel::BASE) {
    return ItemStack{Item{itemId, "Test item", ItemType::CROP, false, quality}, quantity};
}

}  // namespace

TEST(PlayerEconomyTest, AddsGoldenCoins) {
    Player player = makePlayer(100);

    player.addGoldenCoins(50);

    EXPECT_EQ(player.getGoldenCoins(), 150u);
}

TEST(PlayerEconomyTest, ClampsGoldenCoinsWhenAdditionOverflows) {
    Player player = makePlayer(std::numeric_limits<uint32_t>::max() - 10);

    player.addGoldenCoins(100);

    EXPECT_EQ(player.getGoldenCoins(), std::numeric_limits<uint32_t>::max());
}

TEST(PlayerEconomyTest, DeductsGoldenCoinsWhenThereAreEnough) {
    Player player = makePlayer(100);

    EXPECT_TRUE(player.deductGoldenCoins(40));
    EXPECT_EQ(player.getGoldenCoins(), 60u);
}

TEST(PlayerEconomyTest, DoesNotDeductGoldenCoinsWhenThereAreNotEnough) {
    Player player = makePlayer(10);

    EXPECT_FALSE(player.deductGoldenCoins(11));
    EXPECT_EQ(player.getGoldenCoins(), 10u);
}

TEST(PlayerInventoryTest, CanAddItemWhenThereIsSpace) {
    Player player = makePlayer();

    EXPECT_TRUE(player.canAddItem(makeStack(TEST_ITEM_ID, 10)));
}

TEST(PlayerInventoryTest, CannotAddItemWhenInventoryIsFull) {
    Player player = makePlayer();
    constexpr uint8_t EMPTY_SLOTS = 5;
    constexpr uint8_t FULL_STACK = ItemStack::MAX_STACK;

    for (uint8_t i = 0; i < EMPTY_SLOTS; ++i) {
        ASSERT_TRUE(player.addItem(makeStack(TEST_ITEM_ID, FULL_STACK)));
    }

    EXPECT_FALSE(player.canAddItem(makeStack(TEST_ITEM_ID, 1)));
    EXPECT_FALSE(player.addItem(makeStack(TEST_ITEM_ID, 1)));
}

TEST(PlayerInventoryTest, CountsItemsAcrossAllQualities) {
    Player player = makePlayer();

    ASSERT_TRUE(player.addItem(makeStack(TEST_ITEM_ID, 20, QualityLevel::BASE)));
    ASSERT_TRUE(player.addItem(makeStack(TEST_ITEM_ID, 30, QualityLevel::EXCELLENT)));

    EXPECT_EQ(player.countItem(TEST_ITEM_ID), 50u);
}

TEST(PlayerInventoryTest, HasItemQuantityWhenCountReachesRequestedAmount) {
    Player player = makePlayer();
    ASSERT_TRUE(player.addItem(makeStack(TEST_ITEM_ID, 15)));

    EXPECT_TRUE(player.hasItemQuantity(TEST_ITEM_ID, 15));
    EXPECT_FALSE(player.hasItemQuantity(TEST_ITEM_ID, 16));
}
