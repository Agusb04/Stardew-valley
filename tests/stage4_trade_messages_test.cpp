#include <gtest/gtest.h>

#include <string>

#include "common/config/game_config.h"
#include "common/items/ItemId.h"
#include "server/model/merchants/merchant.h"
#include "server/model/merchants/merchantCommandParser.h"
#include "server/model/merchants/tradeMessages.h"
#include "server/model/merchants/tradePriceResolver.h"
#include "server/model/merchants/tradeResult.h"

namespace {

TradeResult result(TradeStatus status, ItemId item = ItemId::GOLD, uint32_t quantity = 2,
                   uint32_t unit = 80, uint32_t total = 160) {
    return TradeResult{status, item, quantity, unit, total};
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

}  // namespace

TEST(TradeMessagesTest, DescribesSuccessfulBuyAndSell) {
    const auto buy = tradeResultMessage(result(TradeStatus::SUCCESS), MerchantCommandType::BUY);
    EXPECT_TRUE(contains(buy, "Compraste 2 x"));
    EXPECT_TRUE(contains(buy, "160 monedas"));
    EXPECT_TRUE(contains(buy, "80 monedas c/u"));

    const auto sell = tradeResultMessage(result(TradeStatus::SUCCESS), MerchantCommandType::SELL);
    EXPECT_TRUE(contains(sell, "Vendiste 2 x"));
}

TEST(TradeMessagesTest, UsesSingularForOneCoin) {
    const auto message = tradeResultMessage(result(TradeStatus::SUCCESS, ItemId::GOLD, 1, 1, 1),
                                            MerchantCommandType::SELL);
    EXPECT_TRUE(contains(message, "por 1 moneda ("));
}

TEST(TradeMessagesTest, EveryFailureHasDistinctExplanation) {
    const TradeStatus failures[] = {TradeStatus::INVALID_QUANTITY,  TradeStatus::UNKNOWN_PRODUCT,
                                    TradeStatus::UNKNOWN_ITEM,      TradeStatus::ITEM_NOT_OFFERED,
                                    TradeStatus::ITEM_NOT_ACCEPTED, TradeStatus::PROTECTED_ITEM,
                                    TradeStatus::PRICE_UNAVAILABLE, TradeStatus::PRICE_OVERFLOW,
                                    TradeStatus::INSUFFICIENT_GOLD, TradeStatus::INVENTORY_FULL,
                                    TradeStatus::INSUFFICIENT_ITEMS};
    for (size_t i = 0; i < sizeof(failures) / sizeof(failures[0]); ++i) {
        const auto first = tradeResultMessage(result(failures[i]), MerchantCommandType::BUY);
        EXPECT_TRUE(contains(first, "No se pudo")) << i;
        for (size_t j = i + 1; j < sizeof(failures) / sizeof(failures[0]); ++j) {
            EXPECT_NE(first, tradeResultMessage(result(failures[j]), MerchantCommandType::BUY));
        }
    }
}

TEST(TradeMessagesTest, FailureWithoutItemDoesNotCrash) {
    const TradeResult noItem{TradeStatus::PRICE_UNAVAILABLE, std::nullopt, 0, 0, 0};
    EXPECT_TRUE(contains(tradeResultMessage(noItem, MerchantCommandType::BUY), "ese ítem"));
}

TEST(TradeMessagesTest, InvalidCommandMessageListsCommands) {
    const auto message = invalidCommandMessage();
    EXPECT_TRUE(contains(message, "/consultar_catalogo"));
    EXPECT_TRUE(contains(message, "/comprar"));
    EXPECT_TRUE(contains(message, "/vender"));
}

TEST(TradeMessagesTest, CatalogListsOffersWithPrices) {
    GameConfig config;
    config.prices["strawberry_seed"].buy_price = 10;
    config.prices["gold"].sell_price = 80;
    Merchant merchant("Pierre", {{"semilla_frutilla", ItemId::STRAWBERRY_SEED, true, false},
                                 {"oro", ItemId::GOLD, false, true},
                                 {"sin_precio", ItemId::STRAWBERRY, true, false}});

    const auto message = catalogMessage(merchant, TradePriceResolver(config));

    EXPECT_TRUE(contains(message, "Catálogo de Pierre"));
    EXPECT_TRUE(contains(message, "semilla_frutilla"));
    EXPECT_TRUE(contains(message, "comprás a 10 monedas"));
    EXPECT_TRUE(contains(message, "vendés a 80 monedas"));
    EXPECT_FALSE(contains(message, "sin_precio"));
}

TEST(TradeMessagesTest, EmptyCatalogSaysSo) {
    GameConfig config;
    Merchant merchant("Clint", {});

    EXPECT_TRUE(contains(catalogMessage(merchant, TradePriceResolver(config)),
                         "No hay productos disponibles"));
}
