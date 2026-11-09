#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "common/items/ItemId.h"
#include "server/model/entities/item.h"
#include "server/model/entities/player.h"
#include "server/model/items/itemFactory.h"
#include "server/model/merchants/merchant.h"
#include "server/model/merchants/merchantManager.h"
#include "server/model/merchants/tradeOffer.h"
#include "server/model/merchants/tradeResult.h"

namespace {

PlayerConfig playerConfig() {
    PlayerConfig config;
    config.initial_health = 100.0F;
    config.initial_energy = 100.0F;
    config.weapon_damage = 10.0F;
    config.movement_speed = 5.0F;
    return config;
}

Merchant merchantWith(std::vector<TradeOffer> offers) {
    return Merchant("Comerciante", std::move(offers));
}

GameConfig tradeConfig() {
    GameConfig config;
    config.prices["strawberry_seed"].buy_price = 10;
    config.prices["gold"].sell_price = 80;
    config.prices["strawberry"].sell_price = 25;
    return config;
}

void fillRemainingInventory(Player& player) {
    const auto gold = ItemFactory::createFromCatalog(static_cast<uint16_t>(ItemId::GOLD));
    ASSERT_TRUE(gold.has_value());
    for (int i = 0; i < 5; ++i) {
        ASSERT_TRUE(player.addItem(ItemStack{*gold, ItemStack::MAX_STACK}));
    }
}

}  // namespace

TEST(MerchantTest, FindsOffersByCommandProductKey) {
    Merchant merchant = merchantWith({{"semilla_frutilla", ItemId::STRAWBERRY_SEED, true, false}});

    const auto offer = merchant.findOffer("semilla_frutilla");

    ASSERT_TRUE(offer.has_value());
    EXPECT_EQ(offer->itemId, ItemId::STRAWBERRY_SEED);
    EXPECT_FALSE(merchant.findOffer("otra_cosa").has_value());
}

TEST(MerchantManagerTest, BuysOfferedItemAtomically) {
    GameConfig config = tradeConfig();
    MerchantManager manager(config);
    Merchant merchant = merchantWith({{"semilla_frutilla", ItemId::STRAWBERRY_SEED, true, false}});
    Player player(1, "Lucas", {0.0F, 0.0F}, 100, playerConfig());

    const TradeResult result = manager.buy(player, merchant, "semilla_frutilla", 3);

    EXPECT_TRUE(result.succeeded());
    EXPECT_EQ(result.unitPrice, 10u);
    EXPECT_EQ(result.totalPrice, 30u);
    EXPECT_EQ(player.getGoldenCoins(), 70u);
    EXPECT_EQ(player.countItem(static_cast<uint16_t>(ItemId::STRAWBERRY_SEED)), 3u);
}

TEST(MerchantManagerTest, RejectsInvalidQuantityAndUnknownProductWithoutMutation) {
    GameConfig config = tradeConfig();
    MerchantManager manager(config);
    Merchant merchant = merchantWith({{"semilla_frutilla", ItemId::STRAWBERRY_SEED, true, false}});
    Player player(1, "Lucas", {0.0F, 0.0F}, 100, playerConfig());

    EXPECT_EQ(manager.buy(player, merchant, "semilla_frutilla", 0).status,
              TradeStatus::INVALID_QUANTITY);
    EXPECT_EQ(manager.buy(player, merchant, "desconocido", 1).status, TradeStatus::UNKNOWN_PRODUCT);
    EXPECT_EQ(player.getGoldenCoins(), 100u);
}

TEST(MerchantManagerTest, ValidatesOfferPriceGoldAndCapacityBeforeBuying) {
    GameConfig config = tradeConfig();
    MerchantManager manager(config);
    Player player(1, "Lucas", {0.0F, 0.0F}, 5, playerConfig());

    Merchant notForSale = merchantWith({{"oro", ItemId::GOLD, false, true}});
    EXPECT_EQ(manager.buy(player, notForSale, "oro", 1).status, TradeStatus::ITEM_NOT_OFFERED);

    Merchant missingPrice = merchantWith({{"cofre", ItemId::CHEST, true, false}});
    EXPECT_EQ(manager.buy(player, missingPrice, "cofre", 1).status, TradeStatus::PRICE_UNAVAILABLE);

    Merchant seeds = merchantWith({{"semilla_frutilla", ItemId::STRAWBERRY_SEED, true, false}});
    EXPECT_EQ(manager.buy(player, seeds, "semilla_frutilla", 1).status,
              TradeStatus::INSUFFICIENT_GOLD);

    Player fullPlayer(2, "Full", {0.0F, 0.0F}, 1000, playerConfig());
    fillRemainingInventory(fullPlayer);
    EXPECT_EQ(manager.buy(fullPlayer, seeds, "semilla_frutilla", 1).status,
              TradeStatus::INVENTORY_FULL);
    EXPECT_EQ(fullPlayer.getGoldenCoins(), 1000u);
}

TEST(MerchantManagerTest, RejectsProtectedItemsEvenIfMerchantMisconfigured) {
    GameConfig config = tradeConfig();
    config.prices["fake_pickaxe"].buy_price = 1;
    MerchantManager manager(config);
    Merchant merchant = merchantWith({{"pico", ItemId::PICKAXE, true, true}});
    Player player(1, "Lucas", {0.0F, 0.0F}, 100, playerConfig());

    EXPECT_EQ(manager.buy(player, merchant, "pico", 1).status, TradeStatus::PROTECTED_ITEM);
    EXPECT_EQ(manager.sell(player, merchant, "pico", 1).status, TradeStatus::PROTECTED_ITEM);
    EXPECT_EQ(player.getGoldenCoins(), 100u);
}

TEST(MerchantManagerTest, SellsAcceptedItemAndRemovesItFromInventory) {
    GameConfig config = tradeConfig();
    MerchantManager manager(config);
    Merchant merchant = merchantWith({{"orbe_oro", ItemId::GOLD, false, true}});
    Player player(1, "Lucas", {0.0F, 0.0F}, 10, playerConfig());
    const auto gold = ItemFactory::createFromCatalog(static_cast<uint16_t>(ItemId::GOLD));
    ASSERT_TRUE(gold.has_value());
    ASSERT_TRUE(player.addItem(ItemStack{*gold, 5}));

    const TradeResult result = manager.sell(player, merchant, "orbe_oro", 3);

    EXPECT_TRUE(result.succeeded());
    EXPECT_EQ(result.totalPrice, 240u);
    EXPECT_EQ(player.getGoldenCoins(), 250u);
    EXPECT_EQ(player.countItem(static_cast<uint16_t>(ItemId::GOLD)), 2u);
}

TEST(MerchantManagerTest, ValidatesAcceptedItemAndOwnedQuantityBeforeSelling) {
    GameConfig config = tradeConfig();
    MerchantManager manager(config);
    Player player(1, "Lucas", {0.0F, 0.0F}, 10, playerConfig());

    Merchant notAccepted =
            merchantWith({{"semilla_frutilla", ItemId::STRAWBERRY_SEED, true, false}});
    EXPECT_EQ(manager.sell(player, notAccepted, "semilla_frutilla", 1).status,
              TradeStatus::ITEM_NOT_ACCEPTED);

    Merchant goldBuyer = merchantWith({{"orbe_oro", ItemId::GOLD, false, true}});
    EXPECT_EQ(manager.sell(player, goldBuyer, "orbe_oro", 1).status,
              TradeStatus::INSUFFICIENT_ITEMS);
    EXPECT_EQ(player.getGoldenCoins(), 10u);
}

TEST(MerchantManagerTest, RejectsPurchaseWhenTotalPriceOverflowsUint32) {
    GameConfig config;
    config.prices["gold"].buy_price = 100000;
    MerchantManager manager(config);
    Merchant merchant = merchantWith({{"oro", ItemId::GOLD, true, false}});
    Player player(1, "Lucas", {0.0F, 0.0F}, 100000, playerConfig());

    const TradeResult result = manager.buy(player, merchant, "oro", 50000);

    EXPECT_EQ(result.status, TradeStatus::PRICE_OVERFLOW);
    EXPECT_EQ(player.getGoldenCoins(), 100000u);
    EXPECT_EQ(player.countItem(static_cast<uint16_t>(ItemId::GOLD)), 0u);
}

TEST(MerchantManagerTest, BuysMoreThanOneStack) {
    GameConfig config = tradeConfig();
    MerchantManager manager(config);
    Merchant merchant = merchantWith({{"semilla_frutilla", ItemId::STRAWBERRY_SEED, true, false}});
    Player player(1, "Lucas", {0.0F, 0.0F}, 1000, playerConfig());

    const TradeResult result = manager.buy(player, merchant, "semilla_frutilla", 55);

    EXPECT_TRUE(result.succeeded());
    EXPECT_EQ(result.totalPrice, 550u);
    EXPECT_EQ(player.getGoldenCoins(), 450u);
    EXPECT_EQ(player.countItem(static_cast<uint16_t>(ItemId::STRAWBERRY_SEED)), 55u);
}

TEST(MerchantManagerTest, SellsItemsSplitAcrossSeveralStacks) {
    GameConfig config = tradeConfig();
    MerchantManager manager(config);
    Merchant merchant = merchantWith({{"orbe_oro", ItemId::GOLD, false, true}});
    Player player(1, "Lucas", {0.0F, 0.0F}, 0, playerConfig());
    const auto gold = ItemFactory::createFromCatalog(static_cast<uint16_t>(ItemId::GOLD));
    ASSERT_TRUE(gold.has_value());
    ASSERT_TRUE(player.addItem(ItemStack{*gold, 50}));
    ASSERT_TRUE(player.addItem(ItemStack{*gold, 10}));

    const TradeResult result = manager.sell(player, merchant, "orbe_oro", 60);

    EXPECT_TRUE(result.succeeded());
    EXPECT_EQ(result.totalPrice, 4800u);
    EXPECT_EQ(player.getGoldenCoins(), 4800u);
    EXPECT_EQ(player.countItem(static_cast<uint16_t>(ItemId::GOLD)), 0u);
}

TEST(MerchantManagerTest, UsesQualityPriceWhenSellingCrops) {
    GameConfig config = tradeConfig();
    MerchantManager manager(config);
    Merchant merchant = merchantWith({{"frutilla", ItemId::STRAWBERRY, false, true}});
    Player player(1, "Lucas", {0.0F, 0.0F}, 0, playerConfig());
    const auto strawberry = ItemFactory::createFromCatalog(
            static_cast<uint16_t>(ItemId::STRAWBERRY), QualityLevel::GOOD);
    ASSERT_TRUE(strawberry.has_value());
    ASSERT_TRUE(player.addItem(ItemStack{*strawberry, 2}));

    const TradeResult result = manager.sell(player, merchant, "frutilla", 2, QualityLevel::GOOD);

    EXPECT_TRUE(result.succeeded());
    EXPECT_EQ(result.unitPrice, 31u);
    EXPECT_EQ(result.totalPrice, 62u);
    EXPECT_EQ(player.getGoldenCoins(), 62u);
    EXPECT_EQ(player.countItem(static_cast<uint16_t>(ItemId::STRAWBERRY)), 0u);
}
