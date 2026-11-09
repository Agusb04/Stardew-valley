#include <gtest/gtest.h>

#include <string>
#include <utility>
#include <vector>

#include "common/commands/interaction/InteractNpcCommand.h"
#include "common/config/game_config.h"
#include "common/constants/model/MapZone.h"
#include "common/constants/model/PointOfInterest.h"
#include "common/items/ItemId.h"
#include "server/model/entities/player.h"
#include "server/model/gameWorld.h"
#include "server/model/map/gameMap.h"
#include "server/model/merchants/merchant.h"
#include "server/model/merchants/npcInteractionService.h"
#include "server/model/merchants/tradeOffer.h"
#include "tests/test_config.h"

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
    config.prices["strawberry_seed"].buy_price = 10;
    config.prices["gold"].sell_price = 80;
    return config;
}

MapPosition pierrePosition() { return {{200.0F, 300.0F}, MapZone::TOWN_MARKET, 0}; }

MapPosition bedPosition() { return {{105.0F, 105.0F}, MapZone::FARM, 0}; }

Player playerNearPierre() {
    Player player(1, "Lucas", {200.0F, 300.0F}, 100, playerConfig());
    player.setMapPosition(pierrePosition());
    return player;
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

Merchant pierreWithSeeds() {
    return Merchant("Pierre", {{"semilla_frutilla", ItemId::STRAWBERRY_SEED, true, false}});
}

}  // namespace

TEST(NpcInteractionServiceTest, KnowsOnlyMarketPoisAsMerchants) {
    const GameConfig config = marketConfig();
    const NpcInteractionService service(config);

    const Merchant* pierre = service.findMerchant(PointOfInterest::MARKET_PIERRE);

    ASSERT_NE(pierre, nullptr);
    EXPECT_EQ(pierre->getName(), "Pierre");
    EXPECT_EQ(service.findMerchant(PointOfInterest::FARM_HOUSE), nullptr);
}

TEST(NpcInteractionServiceTest, InteractionRequiresProximity) {
    const GameConfig config = marketConfig();
    NpcInteractionService service(config);
    const GameMap map;
    Player player(1, "Lucas", {105.0F, 105.0F}, 100, playerConfig());
    player.setMapPosition(bedPosition());

    const NpcInteractionResult result =
            service.interact(1, player, map, PointOfInterest::MARKET_PIERRE);

    EXPECT_EQ(result.status, NpcInteractionStatus::OUT_OF_RANGE);
    EXPECT_TRUE(contains(result.message, "Pierre"));
    EXPECT_FALSE(service.hasActiveChat(1));
}

TEST(NpcInteractionServiceTest, ClickingNearbyMerchantStartsChat) {
    const GameConfig config = marketConfig();
    NpcInteractionService service(config);
    const GameMap map;
    Player player = playerNearPierre();

    const NpcInteractionResult result =
            service.interact(1, player, map, PointOfInterest::MARKET_PIERRE);

    EXPECT_TRUE(result.succeeded());
    EXPECT_EQ(result.npcName, "Pierre");
    EXPECT_TRUE(contains(result.message, "Hola, soy Pierre"));
    EXPECT_TRUE(contains(result.message, "/consultar_catalogo"));
    EXPECT_TRUE(service.hasActiveChat(1));
    ASSERT_TRUE(service.getActiveChat(1).has_value());
    EXPECT_EQ(*service.getActiveChat(1), PointOfInterest::MARKET_PIERRE);
}

TEST(NpcInteractionServiceTest, ClickingNonMerchantPoiIsRejected) {
    const GameConfig config = marketConfig();
    NpcInteractionService service(config);
    const GameMap map;
    Player player(1, "Lucas", {100.0F, 100.0F}, 100, playerConfig());
    player.setMapPosition({{100.0F, 100.0F}, MapZone::FARM, 0});

    const NpcInteractionResult result =
            service.interact(1, player, map, PointOfInterest::FARM_HOUSE);

    EXPECT_EQ(result.status, NpcInteractionStatus::NOT_A_MERCHANT);
    EXPECT_FALSE(service.hasActiveChat(1));
}

TEST(NpcInteractionServiceTest, CommandsRequireAnActiveChat) {
    const GameConfig config = marketConfig();
    NpcInteractionService service(config);
    const GameMap map;
    Player player = playerNearPierre();

    const NpcInteractionResult result =
            service.handleCommand(1, player, map, "/consultar_catalogo");

    EXPECT_EQ(result.status, NpcInteractionStatus::NO_ACTIVE_CHAT);
}

TEST(NpcInteractionServiceTest, CatalogCommandShowsMerchantOffers) {
    const GameConfig config = marketConfig();
    NpcInteractionService service(config);
    service.setMerchant(PointOfInterest::MARKET_PIERRE, pierreWithSeeds());
    const GameMap map;
    Player player = playerNearPierre();
    ASSERT_TRUE(service.interact(1, player, map, PointOfInterest::MARKET_PIERRE).succeeded());

    const NpcInteractionResult result =
            service.handleCommand(1, player, map, "/consultar_catalogo");

    EXPECT_TRUE(result.succeeded());
    EXPECT_TRUE(contains(result.message, "Catálogo de Pierre"));
    EXPECT_TRUE(contains(result.message, "comprás a 10 monedas"));
}

TEST(NpcInteractionServiceTest, BuyCommandTradesThroughChat) {
    const GameConfig config = marketConfig();
    NpcInteractionService service(config);
    service.setMerchant(PointOfInterest::MARKET_PIERRE, pierreWithSeeds());
    const GameMap map;
    Player player = playerNearPierre();
    ASSERT_TRUE(service.interact(1, player, map, PointOfInterest::MARKET_PIERRE).succeeded());

    const NpcInteractionResult result =
            service.handleCommand(1, player, map, "/comprar semilla_frutilla 3");

    EXPECT_TRUE(result.succeeded());
    EXPECT_TRUE(contains(result.message, "Compraste 3 x"));
    EXPECT_EQ(player.getGoldenCoins(), 70u);
    EXPECT_EQ(player.countItem(static_cast<uint16_t>(ItemId::STRAWBERRY_SEED)), 3u);
}

TEST(NpcInteractionServiceTest, FailedTradeIsExplainedWithoutMutatingPlayer) {
    const GameConfig config = marketConfig();
    NpcInteractionService service(config);
    service.setMerchant(PointOfInterest::MARKET_PIERRE, pierreWithSeeds());
    const GameMap map;
    Player player = playerNearPierre();
    player.deductGoldenCoins(player.getGoldenCoins());
    ASSERT_TRUE(service.interact(1, player, map, PointOfInterest::MARKET_PIERRE).succeeded());

    const NpcInteractionResult result =
            service.handleCommand(1, player, map, "/comprar semilla_frutilla 1");

    EXPECT_TRUE(result.succeeded());
    EXPECT_TRUE(contains(result.message, "No se pudo comprar"));
    EXPECT_EQ(player.getGoldenCoins(), 0u);
    EXPECT_EQ(player.countItem(static_cast<uint16_t>(ItemId::STRAWBERRY_SEED)), 0u);
}

TEST(NpcInteractionServiceTest, WalkingAwayBlocksCommands) {
    const GameConfig config = marketConfig();
    NpcInteractionService service(config);
    const GameMap map;
    Player player = playerNearPierre();
    ASSERT_TRUE(service.interact(1, player, map, PointOfInterest::MARKET_PIERRE).succeeded());

    player.setMapPosition(bedPosition());
    const NpcInteractionResult result =
            service.handleCommand(1, player, map, "/consultar_catalogo");

    EXPECT_EQ(result.status, NpcInteractionStatus::OUT_OF_RANGE);
    EXPECT_TRUE(contains(result.message, "alejaste"));
}

TEST(NpcInteractionServiceTest, ClosingChatForgetsTheMerchant) {
    const GameConfig config = marketConfig();
    NpcInteractionService service(config);
    const GameMap map;
    Player player = playerNearPierre();
    ASSERT_TRUE(service.interact(1, player, map, PointOfInterest::MARKET_PIERRE).succeeded());

    service.closeChat(1);

    EXPECT_FALSE(service.hasActiveChat(1));
    EXPECT_EQ(service.handleCommand(1, player, map, "/consultar_catalogo").status,
              NpcInteractionStatus::NO_ACTIVE_CHAT);
}

TEST(NpcInteractionServiceTest, InvalidCommandShowsUsage) {
    const GameConfig config = marketConfig();
    NpcInteractionService service(config);
    const GameMap map;
    Player player = playerNearPierre();
    ASSERT_TRUE(service.interact(1, player, map, PointOfInterest::MARKET_PIERRE).succeeded());

    const NpcInteractionResult result = service.handleCommand(1, player, map, "/comprar oro");

    EXPECT_EQ(result.status, NpcInteractionStatus::INVALID_COMMAND);
    EXPECT_TRUE(contains(result.message, "/consultar_catalogo"));
    EXPECT_TRUE(contains(result.message, "/comprar"));
}

TEST(NpcInteractionWorldTest, ClickQueuesPrivateGreetingFromMerchant) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "Lucas"));
    world.getNpcInteractions().setMerchant(PointOfInterest::MARKET_PIERRE, Merchant("Pierre", {}));
    Player* player = world.getPlayer(1);
    ASSERT_NE(player, nullptr);
    player->setMapPosition(pierrePosition());

    ASSERT_TRUE(world.interactWithNpc(1, PointOfInterest::MARKET_PIERRE));

    const std::vector<PendingChat> chats = world.takePendingChats();
    ASSERT_EQ(chats.size(), 1u);
    EXPECT_TRUE(chats[0].dto.isPrivate);
    EXPECT_EQ(chats[0].dto.senderName, "Pierre");
    ASSERT_TRUE(chats[0].recipientId.has_value());
    EXPECT_EQ(*chats[0].recipientId, 1u);
    EXPECT_TRUE(contains(chats[0].dto.text, "Hola, soy Pierre"));
}

TEST(NpcInteractionWorldTest, ClickCommandStartsMerchantChat) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "Lucas"));
    world.getNpcInteractions().setMerchant(PointOfInterest::MARKET_PIERRE, Merchant("Pierre", {}));
    Player* player = world.getPlayer(1);
    ASSERT_NE(player, nullptr);
    player->setMapPosition(pierrePosition());

    InteractNpcCommand command(1, PointOfInterest::MARKET_PIERRE);

    ASSERT_TRUE(world.executeGameCommand(1, command));
    EXPECT_TRUE(world.getNpcInteractions().hasActiveChat(1));
    EXPECT_EQ(world.takePendingChats().size(), 1u);
}

TEST(NpcInteractionWorldTest, SlashCommandsGoToTheActiveMerchant) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "Lucas"));
    world.getNpcInteractions().setMerchant(PointOfInterest::MARKET_PIERRE, pierreWithSeeds());
    Player* player = world.getPlayer(1);
    ASSERT_NE(player, nullptr);
    player->setMapPosition(pierrePosition());
    player->addGoldenCoins(1000);
    ASSERT_TRUE(world.interactWithNpc(1, PointOfInterest::MARKET_PIERRE));
    world.takePendingChats();

    ASSERT_TRUE(world.sendChat(1, "/comprar semilla_frutilla 2"));

    const std::vector<PendingChat> chats = world.takePendingChats();
    ASSERT_EQ(chats.size(), 1u);
    EXPECT_EQ(chats[0].dto.senderName, "Pierre");
    EXPECT_TRUE(contains(chats[0].dto.text, "Compraste 2 x"));
    EXPECT_EQ(player->countItem(static_cast<uint16_t>(ItemId::STRAWBERRY_SEED)), 2u);
}

TEST(NpcInteractionWorldTest, ClickingFarMerchantExplainsWhyItFailed) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "Lucas"));

    EXPECT_FALSE(world.interactWithNpc(1, PointOfInterest::MARKET_PIERRE));

    const std::vector<PendingChat> chats = world.takePendingChats();
    ASSERT_EQ(chats.size(), 1u);
    EXPECT_TRUE(contains(chats[0].dto.text, "demasiado lejos"));
}

TEST(NpcInteractionWorldTest, DisconnectingPlayerClosesMerchantChat) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "Lucas"));
    Player* player = world.getPlayer(1);
    ASSERT_NE(player, nullptr);
    player->setMapPosition(pierrePosition());
    ASSERT_TRUE(world.interactWithNpc(1, PointOfInterest::MARKET_PIERRE));

    world.disconnectPlayer(1);

    EXPECT_FALSE(world.getNpcInteractions().hasActiveChat(1));
}
