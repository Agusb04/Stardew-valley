#include <gtest/gtest.h>

#include <optional>
#include <string>

#include "common/items/ItemId.h"
#include "server/model/merchants/merchantCommandParser.h"
#include "server/model/merchants/tradePriceResolver.h"

TEST(MerchantCommandParserTest, ParsesCatalogCommand) {
    const auto command = MerchantCommandParser::parse(" /consultar_catalogo ");

    ASSERT_TRUE(command.has_value());
    EXPECT_EQ(command->type, MerchantCommandType::CONSULT_CATALOG);
    EXPECT_TRUE(command->product.empty());
    EXPECT_EQ(command->quantity, 0u);
}

TEST(MerchantCommandParserTest, ParsesBuyAndSellCommandsFromEnunciado) {
    const auto buy = MerchantCommandParser::parse("/comprar vacas 2");
    ASSERT_TRUE(buy.has_value());
    EXPECT_EQ(buy->type, MerchantCommandType::BUY);
    EXPECT_EQ(buy->product, "vacas");
    EXPECT_EQ(buy->quantity, 2u);

    const auto sell = MerchantCommandParser::parse("/vender orbe_oro 5");
    ASSERT_TRUE(sell.has_value());
    EXPECT_EQ(sell->type, MerchantCommandType::SELL);
    EXPECT_EQ(sell->product, "orbe_oro");
    EXPECT_EQ(sell->quantity, 5u);
}

TEST(MerchantCommandParserTest, RejectsMalformedCommands) {
    EXPECT_FALSE(MerchantCommandParser::parse("").has_value());
    EXPECT_FALSE(MerchantCommandParser::parse("/comprar vacas").has_value());
    EXPECT_FALSE(MerchantCommandParser::parse("/vender oro cinco").has_value());
    EXPECT_FALSE(MerchantCommandParser::parse("/consultar_catalogo extra").has_value());
    EXPECT_FALSE(MerchantCommandParser::parse("/desconocido oro 1").has_value());
}

TEST(MerchantCommandParserTest, NormalizesCaseAndSpaces) {
    const auto command = MerchantCommandParser::parse("  /COMPRAR   Semilla_Frutilla   2 ");

    ASSERT_TRUE(command.has_value());
    EXPECT_EQ(command->type, MerchantCommandType::BUY);
    EXPECT_EQ(command->product, "semilla_frutilla");
    EXPECT_EQ(command->quantity, 2u);
}

TEST(MerchantCommandParserTest, RejectsQuantitiesOutsideUint32) {
    EXPECT_FALSE(MerchantCommandParser::parse("/comprar oro 4294967296").has_value());

    const auto maximum = MerchantCommandParser::parse("/comprar oro 4294967295");
    ASSERT_TRUE(maximum.has_value());
    EXPECT_EQ(maximum->quantity, 4294967295u);
}

TEST(MerchantCommandParserTest, AcceptsZeroSoTheManagerCanRejectIt) {
    const auto command = MerchantCommandParser::parse("/comprar oro 0");

    ASSERT_TRUE(command.has_value());
    EXPECT_EQ(command->quantity, 0u);
}

TEST(TradePriceResolverTest, ResolvesBuyAndSellPricesThroughCatalogKey) {
    GameConfig config;
    config.prices["cow"].buy_price = 80;
    config.prices["gold"].sell_price = 80;

    const TradePriceResolver resolver(config);

    EXPECT_EQ(resolver.getBuyPrice(ItemId::COW), std::optional<uint32_t>{80});
    EXPECT_EQ(resolver.getSellPrice(ItemId::GOLD), std::optional<uint32_t>{80});
}

TEST(TradePriceResolverTest, AppliesCropQualityMultiplierOnSell) {
    GameConfig config;
    config.prices["strawberry"].sell_price = 25;

    const TradePriceResolver resolver(config);

    EXPECT_EQ(resolver.getSellPrice(ItemId::STRAWBERRY, QualityLevel::BASE),
              std::optional<uint32_t>{25});
    EXPECT_EQ(resolver.getSellPrice(ItemId::STRAWBERRY, QualityLevel::GOOD),
              std::optional<uint32_t>{31});
    EXPECT_EQ(resolver.getSellPrice(ItemId::STRAWBERRY, QualityLevel::EXCELLENT),
              std::optional<uint32_t>{50});
}

TEST(TradePriceResolverTest, ReturnsNoPriceWhenDirectionOrCatalogKeyIsUnavailable) {
    GameConfig config;
    config.prices["cow"].buy_price = 80;

    const TradePriceResolver resolver(config);

    EXPECT_FALSE(resolver.getSellPrice(ItemId::COW).has_value());
    EXPECT_FALSE(resolver.getBuyPrice(ItemId::PICKAXE).has_value());
    EXPECT_FALSE(resolver.getBuyPrice(static_cast<ItemId>(9999)).has_value());
}
