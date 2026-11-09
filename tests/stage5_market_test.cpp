#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <set>
#include <string>
#include <vector>

#include "common/config/game_config.h"
#include "common/constants/model/MapZone.h"
#include "common/constants/model/PointOfInterest.h"
#include "common/constants/model/QualityLevel.h"
#include "common/items/ItemId.h"
#include "server/model/entities/item.h"
#include "server/model/entities/player.h"
#include "server/model/items/itemFactory.h"
#include "server/model/map/gameMap.h"
#include "server/model/merchants/marketCatalog.h"
#include "server/model/merchants/merchant.h"
#include "server/model/merchants/merchantManager.h"
#include "server/model/merchants/npcInteractionService.h"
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

GameConfig marketConfig() {
    GameConfig config;
    config.prices["strawberry"].sell_price = 25;
    config.prices["strawberry_seed"].buy_price = 10;
    config.prices["cow"].buy_price = 80;
    config.prices["cow"].sell_price = 80;
    config.prices["chicken"].buy_price = 20;
    config.prices["chicken"].sell_price = 20;
    return config;
}

std::set<std::string> productKeys(const Merchant& merchant) {
    std::set<std::string> keys;
    for (const TradeOffer& offer: merchant.getOffers()) {
        keys.insert(offer.productKey);
    }
    return keys;
}

ItemStack stack(ItemId itemId, QualityLevel quality, uint8_t quantity) {
    const auto item = ItemFactory::createFromCatalog(static_cast<uint16_t>(itemId), quality);
    if (!item.has_value()) {
        return ItemStack{};
    }
    return ItemStack{*item, quantity};
}

MapPosition pierrePosition() { return {{200.0F, 300.0F}, MapZone::TOWN_MARKET, 0}; }

}  // namespace

TEST(MarketCatalogTest, MarnieBuysAndSellsAnimals) {
    const Merchant marnie = MarketCatalog::marnie();

    EXPECT_EQ(marnie.getName(), "Marnie");
    const auto cows = marnie.findOffer("vacas");
    ASSERT_TRUE(cows.has_value());
    EXPECT_EQ(cows->itemId, ItemId::COW);
    EXPECT_TRUE(cows->availableForPurchase);
    EXPECT_TRUE(cows->acceptedForSale);

    const auto chickens = marnie.findOffer("gallinas");
    ASSERT_TRUE(chickens.has_value());
    EXPECT_EQ(chickens->itemId, ItemId::CHICKEN);
    EXPECT_TRUE(chickens->availableForPurchase);
    EXPECT_TRUE(chickens->acceptedForSale);
}

TEST(MarketCatalogTest, ClintOnlyBuysMinerals) {
    const Merchant clint = MarketCatalog::clint();

    EXPECT_EQ(clint.getName(), "Clint");
    const std::set<std::string> keys = productKeys(clint);
    EXPECT_EQ(keys, (std::set<std::string>{"carbon", "lapislazuli", "oro", "plata"}));
    for (const TradeOffer& offer: clint.getOffers()) {
        EXPECT_FALSE(offer.availableForPurchase);
        EXPECT_TRUE(offer.acceptedForSale);
    }
}

TEST(MarketCatalogTest, PierreSellsSeedsAndBuysHarvests) {
    const Merchant pierre = MarketCatalog::pierre();

    EXPECT_EQ(pierre.getName(), "Pierre");
    const std::set<std::string> keys = productKeys(pierre);
    EXPECT_EQ(keys,
              (std::set<std::string>{"semilla_frutilla", "semilla_cebolla_verdeo", "semilla_papa",
                                     "semilla_calabaza", "frutilla", "cebolla_verdeo", "papa",
                                     "calabaza", "leche", "huevo"}));

    for (const std::string key:
         {"semilla_frutilla", "semilla_cebolla_verdeo", "semilla_papa", "semilla_calabaza"}) {
        const auto offer = pierre.findOffer(key);
        ASSERT_TRUE(offer.has_value());
        EXPECT_TRUE(offer->availableForPurchase);
        EXPECT_FALSE(offer->acceptedForSale);
    }
    for (const std::string key:
         {"frutilla", "cebolla_verdeo", "papa", "calabaza", "leche", "huevo"}) {
        const auto offer = pierre.findOffer(key);
        ASSERT_TRUE(offer.has_value());
        EXPECT_FALSE(offer->availableForPurchase);
        EXPECT_TRUE(offer->acceptedForSale);
    }
}

TEST(MarketCatalogTest, RobinRotatesSevenProductsEveryDay) {
    const Merchant day1 = MarketCatalog::robin(1);
    const Merchant day2 = MarketCatalog::robin(2);
    const Merchant day3 = MarketCatalog::robin(3);

    EXPECT_EQ(day1.getName(), "Robin");
    EXPECT_EQ(day1.getOffers().size(), 7u);
    EXPECT_EQ(day2.getOffers().size(), 7u);

    const std::set<std::string> keys1 = productKeys(day1);
    const std::set<std::string> keys2 = productKeys(day2);
    EXPECT_EQ(keys1.size(), 7u);
    EXPECT_EQ(keys2.size(), 7u);

    std::vector<std::string> intersection;
    std::set_intersection(keys1.begin(), keys1.end(), keys2.begin(), keys2.end(),
                          std::back_inserter(intersection));
    EXPECT_TRUE(intersection.empty());
    EXPECT_EQ(productKeys(day3), keys1);

    for (const TradeOffer& offer: day1.getOffers()) {
        EXPECT_TRUE(offer.availableForPurchase);
        EXPECT_FALSE(offer.acceptedForSale);
    }
}

TEST(MarketCatalogTest, NpcInteractionServiceRefreshesRobinWhenDayChanges) {
    const GameConfig config = marketConfig();
    NpcInteractionService service(config);

    const Merchant* robin = service.findMerchant(PointOfInterest::MARKET_ROBIN);
    ASSERT_NE(robin, nullptr);
    const std::set<std::string> day1 = productKeys(*robin);

    service.setDay(2);
    robin = service.findMerchant(PointOfInterest::MARKET_ROBIN);
    ASSERT_NE(robin, nullptr);
    const std::set<std::string> day2 = productKeys(*robin);

    EXPECT_EQ(day1.size(), 7u);
    EXPECT_EQ(day2.size(), 7u);
    EXPECT_NE(day1, day2);
}

TEST(MerchantManagerTest, SellingWithoutQualityUsesLowestQualitiesFirst) {
    const GameConfig config = marketConfig();
    MerchantManager manager(config);
    const Merchant pierre = MarketCatalog::pierre();
    Player player(1, "Lucas", {0.0F, 0.0F}, 100, playerConfig());

    ASSERT_TRUE(player.addItem(stack(ItemId::STRAWBERRY, QualityLevel::BASE, 2)));
    ASSERT_TRUE(player.addItem(stack(ItemId::STRAWBERRY, QualityLevel::GOOD, 1)));

    const TradeResult result = manager.sell(player, pierre, "frutilla", 3);

    ASSERT_TRUE(result.succeeded());
    EXPECT_TRUE(result.mixedQuality);
    EXPECT_EQ(result.unitPrice, 0u);
    EXPECT_EQ(result.totalPrice, 81u);
    EXPECT_EQ(player.countItem(static_cast<uint16_t>(ItemId::STRAWBERRY)), 0u);
}

TEST(NpcInteractionServiceTest, ChatSellMessageOmitsUnitPriceForMixedQualities) {
    const GameConfig config = marketConfig();
    NpcInteractionService service(config);
    const GameMap map;
    Player player(1, "Lucas", {200.0F, 300.0F}, 100, playerConfig());
    player.setMapPosition(pierrePosition());

    ASSERT_TRUE(player.addItem(stack(ItemId::STRAWBERRY, QualityLevel::BASE, 1)));
    ASSERT_TRUE(player.addItem(stack(ItemId::STRAWBERRY, QualityLevel::GOOD, 1)));
    ASSERT_TRUE(service.interact(1, player, map, PointOfInterest::MARKET_PIERRE).succeeded());

    const NpcInteractionResult result = service.handleCommand(1, player, map, "/vender frutilla 2");

    EXPECT_TRUE(result.succeeded());
    EXPECT_NE(result.message.find("Vendiste 2 x Frutilla por 56 monedas."), std::string::npos);
    EXPECT_EQ(result.message.find("c/u"), std::string::npos);
    EXPECT_EQ(player.countItem(static_cast<uint16_t>(ItemId::STRAWBERRY)), 0u);
}
