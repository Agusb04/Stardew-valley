#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

#include "common/constants/model/DungeonLimits.h"
#include "common/constants/model/MapLayout.h"
#include "common/constants/model/StartingLoadout.h"
#include "common/constants/model/cropTypes.h"
#include "common/items/ItemCatalog.h"
#include "common/networking/socket.h"
#include "gtest/gtest.h"
#include "server/lobby/Lobby.h"
#include "server/model/dungeon/dungeon.h"
#include "server/model/entities/player.h"
#include "server/model/farming/crop.h"  // junto a cropTypes.h: antes definían dos veces la misma función
#include "server/model/gameWorld.h"
#include "server/model/map/gameMap.h"
#include "server/network/acceptor_thread.h"
#include "tests/test_config.h"

namespace {

constexpr uint16_t ALICE_ID = 1;
constexpr uint16_t BOB_ID = 2;
constexpr uint16_t CAROL_ID = 3;
constexpr const char* ACCEPTOR_PORT = "34572";

}  // namespace

// ------------------------------------------------------------------------- L1

TEST(LowFindingsTest, StartingToolsMatchTheItemCatalog) {
    const GameConfig config = makeTestConfig();
    const Player player(ALICE_ID, "alice", Position{0.0f, 0.0f}, 0, config.player);

    for (std::size_t slot = 0; slot < STARTING_TOOLS.size(); ++slot) {
        const auto stack = player.getInventorySlot(static_cast<uint8_t>(slot));
        ASSERT_TRUE(stack.has_value()) << "slot " << slot;

        const ItemDefinition* definition =
                ItemCatalog::getInstance().getDefinition(STARTING_TOOLS[slot]);
        ASSERT_NE(definition, nullptr);
        EXPECT_EQ(stack->item.id, static_cast<uint16_t>(STARTING_TOOLS[slot])) << "slot " << slot;
        EXPECT_EQ(stack->item.name, definition->name) << "slot " << slot;
        EXPECT_EQ(stack->item.type, definition->type) << "slot " << slot;
        EXPECT_TRUE(stack->item.isTool) << "slot " << slot;
    }
}

TEST(LowFindingsTest, DungeonLevelsFollowTheSharedLimits) {
    const GameConfig config = makeTestConfig();
    Dungeon dungeon(config);

    EXPECT_NO_THROW(dungeon.getLevel(DUNGEON_MIN_LEVEL));
    EXPECT_NO_THROW(dungeon.getLevel(DUNGEON_MAX_LEVEL));
    EXPECT_THROW(dungeon.getLevel(DUNGEON_MIN_LEVEL - 1), std::out_of_range);
    EXPECT_THROW(dungeon.getLevel(DUNGEON_MAX_LEVEL + 1), std::out_of_range);
}

TEST(LowFindingsTest, MapWalkableLimitsFollowTheSharedLayout) {
    const MapPosition insideFarm{{MapLayout::FARM_SIZE, MapLayout::FARM_SIZE}, MapZone::FARM, 0};
    const MapPosition outsideFarm{{MapLayout::FARM_SIZE + 1.0f, 0.0f}, MapZone::FARM, 0};
    EXPECT_TRUE(GameMap::isPositionWalkable(insideFarm));
    EXPECT_FALSE(GameMap::isPositionWalkable(outsideFarm));

    const MapPosition topLevel{{0.0f, 0.0f}, MapZone::DUNGEON, DUNGEON_MAX_LEVEL};
    const MapPosition belowTop{{0.0f, 0.0f}, MapZone::DUNGEON, DUNGEON_MAX_LEVEL + 1};
    const MapPosition surface{{0.0f, 0.0f}, MapZone::DUNGEON, 0};
    EXPECT_TRUE(GameMap::isPositionWalkable(topLevel));
    EXPECT_FALSE(GameMap::isPositionWalkable(belowTop));
    EXPECT_FALSE(GameMap::isPositionWalkable(surface));
}

TEST(LowFindingsTest, PointsOfInterestComeFromTheSharedLayout) {
    const GameMap map;
    EXPECT_EQ(map.getPoiPosition(PointOfInterest::PLAYER_BED).position, MapLayout::PLAYER_BED);
    EXPECT_EQ(map.getPoiPosition(PointOfInterest::MARKET_ROBIN).position, MapLayout::MARKET_ROBIN);
    EXPECT_EQ(map.getPoiPosition(PointOfInterest::DUNGEON_ENTRANCE).dungeonLevel,
              DUNGEON_MIN_LEVEL);
}

// ------------------------------------------------------------------------- L2

TEST(LowFindingsTest, QualityMultiplierHasASingleDefinition) {
    EXPECT_FLOAT_EQ(getQualityMultiplier(QualityLevel::BASE), 1.0f);
    EXPECT_FLOAT_EQ(getQualityMultiplier(QualityLevel::GOOD), 1.25f);
    EXPECT_FLOAT_EQ(getQualityMultiplier(QualityLevel::PERFECT), 8.0f);
}

// ------------------------------------------------------------------------- L3

TEST(LowFindingsTest, UnknownPointOfInterestIsAnErrorNotAFarmDefault) {
    const GameMap map;
    EXPECT_THROW(map.getPoiPosition(static_cast<PointOfInterest>(200)), std::out_of_range);
}

// ------------------------------------------------------------------------- L4

TEST(LowFindingsTest, AcceptorStopIsIdempotentAndReleasesThePort) {
    {
        AcceptorThread acceptor(ACCEPTOR_PORT,
                                [](Socket&&) { return std::unique_ptr<ClientConnection>(); });
        acceptor.start();
        acceptor.stop();
        EXPECT_NO_THROW(acceptor.stop());  // el segundo stop() no debe propagar la falla
        acceptor.join();
    }
    // Si el socket del aceptador no se cerró, el puerto sigue ocupado.
    EXPECT_NO_THROW(Socket rebound(ACCEPTOR_PORT));
}

// ------------------------------------------------------------------------- L6

TEST(LowFindingsTest, OnlyTheOwnerCanConvertTheGameToMultiplayer) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config);
    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "farm", 4);
    ASSERT_EQ(created.code, GameResultCode::OK);
    ASSERT_EQ(lobby.joinGame(created.inviteCode, BOB_ID, "bob").code, GameResultCode::OK);

    std::shared_ptr<const GameLoop> game = lobby.getGameLoop(created.gameId);
    EXPECT_EQ(lobby.convertToMultiplayer(BOB_ID), GameResultCode::INVALID_OPERATION);
    EXPECT_EQ(lobby.convertToMultiplayer(CAROL_ID), GameResultCode::INVALID_OPERATION);

    EXPECT_EQ(lobby.convertToMultiplayer(ALICE_ID), GameResultCode::OK);
    EXPECT_EQ(game->getMode(), GameMode::MULTIPLAYER);
    EXPECT_TRUE(game->toGameInfo().isMultiplayer);
}

TEST(LowFindingsTest, ConvertingASinglePlayerGameMarksItMultiplayer) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config);
    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "farm", 4);
    std::shared_ptr<const GameLoop> game = lobby.getGameLoop(created.gameId);
    ASSERT_EQ(game->getMode(), GameMode::SINGLE_PLAYER);

    EXPECT_EQ(lobby.convertToMultiplayer(ALICE_ID), GameResultCode::OK);
    EXPECT_EQ(game->getMode(), GameMode::MULTIPLAYER);
}

TEST(LowFindingsTest, QuittingFreesThePlayerAndKeepsTheirState) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config);
    const CreateGameResult first = lobby.createGame(ALICE_ID, "alice", "first", 4);
    ASSERT_EQ(first.code, GameResultCode::OK);
    std::shared_ptr<GameLoop> firstGame = lobby.getGameLoop(first.gameId);

    EXPECT_EQ(lobby.quitGame(ALICE_ID), GameResultCode::OK);
    EXPECT_FALSE(firstGame->isPlayerConnected(ALICE_ID));
    EXPECT_EQ(lobby.getGameForPlayer(ALICE_ID), nullptr);
    EXPECT_EQ(lobby.quitGame(ALICE_ID),
              GameResultCode::INVALID_OPERATION);  // ya no está en ninguna

    // Libre para crear otra partida...
    EXPECT_EQ(lobby.createGame(ALICE_ID, "alice", "second", 4).code, GameResultCode::OK);
    EXPECT_EQ(lobby.quitGame(ALICE_ID), GameResultCode::OK);

    // ...y su jugador de la primera partida sigue ahí: vuelve con su token.
    EXPECT_TRUE(firstGame->getPlayerCopy(ALICE_ID).has_value());
    EXPECT_EQ(lobby.joinGame(first.inviteCode, ALICE_ID, "alice", first.sessionToken).code,
              GameResultCode::OK);
    EXPECT_TRUE(firstGame->isPlayerConnected(ALICE_ID));
}

TEST(LowFindingsTest, QuitAndConvertRequireBeingInAGame) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config);
    EXPECT_EQ(lobby.quitGame(ALICE_ID), GameResultCode::INVALID_OPERATION);
    EXPECT_EQ(lobby.convertToMultiplayer(ALICE_ID), GameResultCode::INVALID_OPERATION);
}
