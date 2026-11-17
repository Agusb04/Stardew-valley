#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "common/config/game_config.h"
#include "common/constants/model/AnimalType.h"
#include "common/constants/model/BundleId.h"
#include "common/constants/model/CropSpecies.h"
#include "common/constants/model/EnemyType.h"
#include "common/items/ItemId.h"
#include "gtest/gtest.h"
#include "server/lobby/Lobby.h"
#include "server/model/community/communityCenter.h"
#include "server/model/entities/player.h"
#include "server/model/farming/farm.h"
#include "server/model/gameWorld.h"
#include "server/model/items/itemFactory.h"
#include "server/model/merchants/marketCatalog.h"
#include "server/persistence/ItemConversion.h"
#include "server/persistence/SaveCodec.h"
#include "server/persistence/SaveData.h"
#include "server/persistence/SaveStore.h"
#include "tests/test_config.h"

namespace {

ItemSave makeItem(uint16_t id, const std::string& name, uint8_t quality, uint8_t quantity) {
    ItemSave item;
    item.id = id;
    item.name = name;
    item.type = 2;
    item.isTool = false;
    item.quality = quality;
    item.quantity = quantity;
    return item;
}

PlayerSave makePlayer(const std::string& name, uint8_t zone) {
    PlayerSave player;
    player.name = name;
    player.zone = zone;
    player.dungeonLevel = zone == 1 ? 3 : 0;
    player.x = 12.5f;
    player.y = -3.25f;
    player.maxHealth = 125.0f;
    player.health = 80.5f;
    player.maxEnergy = 100.0f;
    player.energy = 42.0f;
    player.weaponDamage = 10.0f;
    player.movementSpeed = 100.0f;
    player.facing = 2;
    player.gold = 1234;
    player.skinIndex = 1;
    player.hairIndex = 2;
    player.shirtIndex = 3;
    player.pantsIndex = 4;
    player.hatIndex = 5;
    player.accessoryIndex = 6;
    player.selectedSlot = 4;
    player.unconscious = true;
    player.readyForNextDay = true;
    player.inventory.push_back({0, makeItem(1, "Azada", 0, 1)});
    player.inventory.push_back({5, makeItem(30, "Tomate", 3, 17)});
    return player;
}

SaveData makeSampleSave() {
    SaveData data;
    data.inviteCode = "ABC234";
    data.game.gameName = "granja \"principal\"";
    data.game.ownerName = "alice";
    data.game.mode = 1;
    data.game.maxPlayers = 4;
    data.game.mapId = "default";
    data.clock.day = 7;
    data.clock.dayTimeSeconds = 301.5f;

    data.players.push_back(makePlayer("alice", 0));
    data.players.push_back(makePlayer("bob ñ", 1));

    TileSave tilledTile;
    tilledTile.x = 4.0f;
    tilledTile.y = 5.0f;
    tilledTile.soil = 2;
    CropSave crop;
    crop.id = 9;
    crop.species = 1;
    crop.state = 2;
    crop.currentWaterToday = 1;
    crop.currentGrowthDays = 3;
    crop.hoursWaitingForWater = 11;
    crop.hoursWaitingForHarvest = 22;
    tilledTile.crop = crop;
    TileSave emptyTile;
    emptyTile.x = 6.0f;
    emptyTile.y = 5.0f;
    emptyTile.soil = 1;
    data.farm.tiles = {tilledTile, emptyTile};
    data.farm.animals.push_back({3, 1, 8.0f, 9.0f, 2, true});
    data.farm.droppedProducts.push_back({1, 2.0f, 3.0f, 4});
    data.farm.nextCropId = 10;
    data.farm.nextAnimalId = 4;
    data.farm.hourAccumulatorSeconds = 17.25f;

    BundleSave bundle;
    bundle.id = 2;
    bundle.completed = false;
    bundle.progress = 6;
    bundle.donated = {1, 0, 5};
    data.community.bundles.push_back(bundle);
    data.community.skeletonLevels = {1, 2, 4};
    data.community.vampirePairs.push_back({3, 100, 101, true, false});
    data.community.orcKills.push_back({7, 2});
    data.community.skullSurvived = true;

    data.groundItems.push_back({makeItem(40, "Piedra", 0, 9), 1, 3, 1.5f, 2.5f});
    data.sessionTokens.push_back({"alice", "0123456789abcdef0123456789abcdef"});
    data.sessionTokens.push_back({"bob ñ", "fedcba9876543210fedcba9876543210"});
    return data;
}

std::string render(const toml::table& table) {
    std::ostringstream out;
    out << table;
    return out.str();
}

toml::table parse(const std::string& text) { return toml::parse(text); }

}  // namespace

TEST(PersistenceTest, CodecRoundTripsAFullSaveData) {
    const SaveData original = makeSampleSave();

    const SaveData decoded = SaveCodec::decode(SaveCodec::encode(original));

    EXPECT_EQ(decoded, original);
}

TEST(PersistenceTest, CodecRoundTripsThroughTomlText) {
    const SaveData original = makeSampleSave();

    const SaveData decoded = SaveCodec::decode(parse(render(SaveCodec::encode(original))));

    EXPECT_EQ(decoded, original);
}

TEST(PersistenceTest, CodecRoundTripsAnEmptyWorld) {
    SaveData original;
    original.inviteCode = "ZZZ999";

    const SaveData decoded = SaveCodec::decode(parse(render(SaveCodec::encode(original))));

    EXPECT_EQ(decoded, original);
}

TEST(PersistenceTest, DecodeRejectsUnknownVersion) {
    toml::table table = SaveCodec::encode(makeSampleSave());
    table.insert_or_assign("version", static_cast<int64_t>(SAVE_FORMAT_VERSION + 1));

    EXPECT_THROW(SaveCodec::decode(table), SaveError);
}

TEST(PersistenceTest, DecodeRejectsMissingFields) {
    toml::table noClock = SaveCodec::encode(makeSampleSave());
    noClock.erase("clock");
    EXPECT_THROW(SaveCodec::decode(noClock), SaveError);

    toml::table noInviteCode = SaveCodec::encode(makeSampleSave());
    noInviteCode.erase("invite_code");
    EXPECT_THROW(SaveCodec::decode(noInviteCode), SaveError);

    EXPECT_THROW(SaveCodec::decode(toml::table{}), SaveError);
}

TEST(PersistenceTest, DecodeRejectsNonFiniteAndHugeFloats) {
    for (const double bad:
         {std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(),
          -std::numeric_limits<double>::infinity(), 1e30}) {
        toml::table table = SaveCodec::encode(makeSampleSave());
        table["clock"].as_table()->insert_or_assign("day_time_seconds", bad);
        EXPECT_THROW(SaveCodec::decode(table), SaveError) << bad;

        toml::table position = SaveCodec::encode(makeSampleSave());
        (*position["players"].as_array())[0].as_table()->insert_or_assign("x", bad);
        EXPECT_THROW(SaveCodec::decode(position), SaveError) << bad;
    }
}

TEST(PersistenceTest, DecodeRejectsWronglyTypedAndOutOfRangeFields) {
    toml::table wrongType = SaveCodec::encode(makeSampleSave());
    wrongType.insert_or_assign("invite_code", 42);
    EXPECT_THROW(SaveCodec::decode(wrongType), SaveError);

    // Un byte de 300 no entra en uint8_t: es un archivo corrupto, no se trunca en silencio.
    toml::table tooBig = SaveCodec::encode(makeSampleSave());
    tooBig["game"].as_table()->insert_or_assign("max_players", 300);
    EXPECT_THROW(SaveCodec::decode(tooBig), SaveError);

    toml::table negative = SaveCodec::encode(makeSampleSave());
    negative["clock"].as_table()->insert_or_assign("day", -1);
    EXPECT_THROW(SaveCodec::decode(negative), SaveError);
}

// ------------------------------------------------------------------ SaveStore

namespace {

std::string readFile(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream content;
    content << in.rdbuf();
    return content.str();
}

void writeFile(const std::filesystem::path& path, const std::string& content) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out << content;
}

}  // namespace

class SaveStoreTest: public ::testing::Test {
protected:
    std::filesystem::path dir;

    void SetUp() override {
        static std::atomic<int> counter{0};
        dir = std::filesystem::temp_directory_path() /
              ("taller_saves_" + std::to_string(::getpid()) + "_" + std::to_string(counter++));
        std::filesystem::remove_all(dir);
    }

    void TearDown() override { std::filesystem::remove_all(dir); }
};

TEST_F(SaveStoreTest, SaveThenLoadRoundTrips) {
    SaveStore store(dir);
    const SaveData original = makeSampleSave();

    ASSERT_TRUE(store.save(original));  // crea la carpeta si no existe

    EXPECT_TRUE(store.exists("ABC234"));
    const std::optional<SaveData> loaded = store.load("ABC234");
    ASSERT_TRUE(loaded.has_value());
    EXPECT_EQ(*loaded, original);
    EXPECT_FALSE(std::filesystem::exists(dir / "ABC234.toml.tmp"));
}

TEST_F(SaveStoreTest, SavingAgainReplacesTheFile) {
    SaveStore store(dir);
    SaveData data = makeSampleSave();
    ASSERT_TRUE(store.save(data));

    data.clock.day = 99;
    ASSERT_TRUE(store.save(data));

    EXPECT_EQ(store.load("ABC234")->clock.day, 99u);
}

TEST_F(SaveStoreTest, LoadingAnUnknownGameReturnsNothing) {
    SaveStore store(dir);

    EXPECT_FALSE(store.exists("ABC234"));
    EXPECT_FALSE(store.load("ABC234").has_value());
}

TEST_F(SaveStoreTest, InviteCodeValidationAcceptsOnlyTheLobbyAlphabet) {
    EXPECT_TRUE(SaveStore::isValidInviteCode("ABC234"));
    EXPECT_TRUE(SaveStore::isValidInviteCode("ZZZ999"));
    EXPECT_FALSE(SaveStore::isValidInviteCode(""));
    EXPECT_FALSE(SaveStore::isValidInviteCode("ABC23"));    // corto
    EXPECT_FALSE(SaveStore::isValidInviteCode("ABC2345"));  // largo
    EXPECT_FALSE(SaveStore::isValidInviteCode("abc234"));   // minúsculas: se normaliza antes
    EXPECT_FALSE(SaveStore::isValidInviteCode("ABC0O1"));   // 0, O y 1 no están en el alfabeto
    EXPECT_FALSE(SaveStore::isValidInviteCode("../../x"));
    EXPECT_FALSE(SaveStore::isValidInviteCode("AB/234"));
    EXPECT_FALSE(SaveStore::isValidInviteCode(std::string("ABC23\0", 7)));
}

TEST_F(SaveStoreTest, RejectsInvalidInviteCodesWithoutTouchingTheDisk) {
    SaveStore store(dir);
    SaveData data = makeSampleSave();
    data.inviteCode = "../escape";

    EXPECT_FALSE(store.save(data));
    EXPECT_FALSE(store.load("../escape").has_value());
    EXPECT_FALSE(store.exists("../escape"));
    EXPECT_FALSE(std::filesystem::exists(dir));
    EXPECT_FALSE(std::filesystem::exists(dir.parent_path() / "escape.toml"));
}

TEST_F(SaveStoreTest, OrphanTmpFileIsNotAGame) {
    std::filesystem::create_directories(dir);
    writeFile(dir / "ABC234.toml.tmp", "version = 1\n");
    SaveStore store(dir);

    EXPECT_FALSE(store.exists("ABC234"));
    EXPECT_FALSE(store.load("ABC234").has_value());
}

TEST_F(SaveStoreTest, ListsOnlyValidSavedGames) {
    SaveStore store(dir);
    SaveData first = makeSampleSave();
    first.inviteCode = "ABC234";
    first.game.gameName = "primera";
    SaveData second = makeSampleSave();
    second.inviteCode = "DEF567";
    second.game.gameName = "segunda";
    ASSERT_TRUE(store.save(first));
    ASSERT_TRUE(store.save(second));
    writeFile(dir / "GHJ789.toml", "esto no es toml = = [");
    writeFile(dir / "ABC234.toml.tmp", "temporal");

    const std::vector<SaveData> saves = store.list();

    ASSERT_EQ(saves.size(), 2u);
    EXPECT_EQ(saves[0].inviteCode, "ABC234");
    EXPECT_EQ(saves[1].inviteCode, "DEF567");
}

TEST_F(SaveStoreTest, CorruptFileThrowsAndIsNotModified) {
    std::filesystem::create_directories(dir);
    const std::string garbage = "esto no es toml = = [";
    writeFile(dir / "ABC234.toml", garbage);
    SaveStore store(dir);

    EXPECT_THROW(store.load("ABC234"), SaveError);
    EXPECT_EQ(readFile(dir / "ABC234.toml"), garbage);
}

TEST_F(SaveStoreTest, UnknownVersionThrowsAndIsNotModified) {
    SaveStore store(dir);
    ASSERT_TRUE(store.save(makeSampleSave()));
    toml::table table = SaveCodec::encode(makeSampleSave());
    table.insert_or_assign("version", static_cast<int64_t>(SAVE_FORMAT_VERSION + 1));
    writeFile(dir / "ABC234.toml", render(table));
    const std::string before = readFile(dir / "ABC234.toml");

    EXPECT_THROW(store.load("ABC234"), SaveError);
    EXPECT_EQ(readFile(dir / "ABC234.toml"), before);
}

TEST_F(SaveStoreTest, FailedSaveKeepsThePreviousFile) {
    SaveStore store(dir);
    SaveData data = makeSampleSave();
    ASSERT_TRUE(store.save(data));
    const std::string before = readFile(dir / "ABC234.toml");

    // Con un directorio ocupando el nombre del temporal, abrirlo para escribir falla.
    std::filesystem::create_directory(dir / "ABC234.toml.tmp");
    data.clock.day = 50;

    EXPECT_FALSE(store.save(data));
    EXPECT_EQ(readFile(dir / "ABC234.toml"), before);
    EXPECT_EQ(store.load("ABC234")->clock.day, 7u);
}

// ----------------------------------------------------- captura y restauración

namespace {

constexpr uint16_t ALICE_ID = 1;
constexpr uint16_t BOB_ID = 2;
constexpr uint16_t NEW_CLIENT_ID = 7;

GameInfo makeGameInfo() {
    GameInfo info;
    info.id = 1;
    info.gameName = "granja";
    info.ownerName = "alice";
    info.maxPlayers = 4;
    return info;
}

// Mundo con algo de todo: jugadores, granja trabajada, centro comunitario con progreso, reloj
// avanzado e ítem tirado en el suelo.
void populate(GameWorld& world) {
    ASSERT_TRUE(world.addPlayer(ALICE_ID, "alice", CharacterAppearance{1, 2, 3, 4, 5, 6}));
    ASSERT_TRUE(world.addPlayer(BOB_ID, "bob"));
    Player* alice = world.getPlayer(ALICE_ID);
    ASSERT_NE(alice, nullptr);
    alice->addGoldenCoins(500);
    alice->takeDamage(30.0f);
    alice->consumeEnergy(12.0f);
    alice->selectSlot(3);
    ASSERT_TRUE(alice->addItem(ItemFactory::createFromHarvest(
                                       HarvestResult{CropSpecies::POTATO, QualityLevel::EXCELLENT})
                                       .value()));

    Farm& farm = world.getFarm();
    ASSERT_TRUE(farm.till(4.0f, 5.0f));
    ASSERT_TRUE(farm.till(6.0f, 5.0f));
    ASSERT_TRUE(farm.plant(4.0f, 5.0f, CropSpecies::STRAWBERRY));
    ASSERT_TRUE(farm.water(4.0f, 5.0f));
    ASSERT_TRUE(farm.addAnimal(AnimalType::COW, Position{8.0f, 9.0f}));
    farm.advanceDay();
    farm.updateHourlyTick();

    CommunityCenter& center = world.getCommunityCenter();
    center.donateItem(BundleId::METALS, ItemId::COAL, QualityLevel::BASE, 4);
    center.registerSkeletonKill(1);
    center.registerSkeletonKill(2);
    center.registerVampireKill(3, 100, 101, EnemyType::VAMPIRE_MALE);
    center.registerOrcKill(7);

    world.updateTick(12.5f);
}

}  // namespace

TEST(WorldPersistenceTest, CaptureThenRestoreGivesAnEqualWorld) {
    const GameConfig config = makeTestConfig();
    GameWorld original(config, GameMode::MULTIPLAYER, makeGameInfo());
    populate(original);
    const SaveData saved = original.captureState();

    GameWorld restored(config, GameMode::SINGLE_PLAYER, makeGameInfo());
    restored.restoreState(saved);

    EXPECT_EQ(restored.captureState(), saved);
}

TEST(WorldPersistenceTest, CaptureSurvivesTheTomlRoundTrip) {
    const GameConfig config = makeTestConfig();
    GameWorld original(config, GameMode::MULTIPLAYER, makeGameInfo());
    populate(original);
    const SaveData saved = original.captureState();

    const SaveData reloaded = SaveCodec::decode(parse(render(SaveCodec::encode(saved))));

    GameWorld restored(config, GameMode::SINGLE_PLAYER, makeGameInfo());
    restored.restoreState(reloaded);
    EXPECT_EQ(restored.captureState(), saved);
}

TEST(WorldPersistenceTest, PlayersAreRestoredDisconnectedAndReconnectByName) {
    const GameConfig config = makeTestConfig();
    GameWorld original(config, GameMode::MULTIPLAYER, makeGameInfo());
    populate(original);

    GameWorld restored(config, GameMode::SINGLE_PLAYER, makeGameInfo());
    restored.restoreState(original.captureState());

    EXPECT_EQ(restored.getState(), GameState::PAUSED);
    EXPECT_EQ(restored.getMode(), GameMode::MULTIPLAYER);
    EXPECT_FALSE(restored.hasConnectedPlayers());

    const std::optional<uint16_t> placeholder = restored.findPlayerByName("alice");
    ASSERT_TRUE(placeholder.has_value());
    EXPECT_FALSE(restored.isPlayerConnected(*placeholder));
    ASSERT_TRUE(restored.reconnectPlayer(*placeholder, NEW_CLIENT_ID));

    const Player* alice = restored.getPlayer(NEW_CLIENT_ID);
    ASSERT_NE(alice, nullptr);
    EXPECT_EQ(alice->getName(), "alice");
    EXPECT_EQ(alice->getGoldenCoins(), original.getPlayer(ALICE_ID)->getGoldenCoins());
    EXPECT_FLOAT_EQ(alice->getHealth(), original.getPlayer(ALICE_ID)->getHealth());
    EXPECT_EQ(alice->getSelectedSlot(), 3);
    EXPECT_EQ(alice->getAppearance().accessoryIndex, 6);
    EXPECT_EQ(alice->countItem(static_cast<uint16_t>(ItemId::POTATO)), 1u);
}

TEST(WorldPersistenceTest, ClockFarmAndCommunityCenterAreRestored) {
    const GameConfig config = makeTestConfig();
    GameWorld original(config, GameMode::MULTIPLAYER, makeGameInfo());
    populate(original);

    GameWorld restored(config, GameMode::SINGLE_PLAYER, makeGameInfo());
    restored.restoreState(original.captureState());

    EXPECT_EQ(restored.getCurrentDay(), original.getCurrentDay());
    EXPECT_FLOAT_EQ(restored.getDayTimeSeconds(), original.getDayTimeSeconds());
    EXPECT_EQ(restored.getFarm().toSave(), original.getFarm().toSave());
    EXPECT_EQ(restored.getFarm().getAnimals().size(), 1u);
    EXPECT_EQ(restored.getCommunityCenter().toSave(), original.getCommunityCenter().toSave());
}

TEST(WorldPersistenceTest, RestoresRobinDayAndMarketRewardState) {
    const GameConfig config = makeTestConfig();
    GameWorld original(config, GameMode::SINGLE_PLAYER, makeGameInfo());
    SaveData saved = original.captureState();
    saved.clock.day = 8;
    saved.community.marketRewardPending = false;
    saved.community.marketRewardActive = true;
    saved.community.marketRewardDay = 8;

    GameWorld restored(config, GameMode::SINGLE_PLAYER, makeGameInfo());
    restored.restoreState(saved);

    const SaveData roundTrip = restored.captureState();
    EXPECT_TRUE(roundTrip.community.marketRewardActive);
    EXPECT_FALSE(roundTrip.community.marketRewardPending);
    EXPECT_EQ(roundTrip.community.marketRewardDay, 8u);

    const Merchant* robin =
            restored.getNpcInteractions().findMerchant(PointOfInterest::MARKET_ROBIN);
    ASSERT_NE(robin, nullptr);
    const Merchant expected = MarketCatalog::robin(8);
    ASSERT_EQ(robin->getOffers().size(), expected.getOffers().size());
    for (std::size_t i = 0; i < expected.getOffers().size(); ++i) {
        EXPECT_EQ(robin->getOffers()[i].productKey, expected.getOffers()[i].productKey);
    }
}

TEST(WorldPersistenceTest, GroundItemsAreRestored) {
    const GameConfig config = makeTestConfig();
    GameWorld original(config, GameMode::SINGLE_PLAYER, makeGameInfo());
    SaveData saved = original.captureState();
    saved.groundItems.push_back(GroundItemSave{makeItem(40, "Piedra", 0, 9), 3, 2, 1.5f, 2.5f});

    GameWorld restored(config, GameMode::SINGLE_PLAYER, makeGameInfo());
    restored.restoreState(saved);

    ASSERT_EQ(restored.getGroundItems().size(), 1u);
    EXPECT_EQ(restored.getGroundItems()[0].stack.quantity, 9);
    EXPECT_EQ(restored.captureState(), saved);
}

TEST(WorldPersistenceTest, PlayerSavedInTheDungeonRespawnsOnTheFarm) {
    const GameConfig config = makeTestConfig();
    GameWorld original(config, GameMode::SINGLE_PLAYER, makeGameInfo());
    ASSERT_TRUE(original.addPlayer(ALICE_ID, "alice"));
    SaveData saved = original.captureState();
    saved.players[0].zone = 3;  // MapZone::DUNGEON
    saved.players[0].dungeonLevel = 4;

    GameWorld restored(config, GameMode::SINGLE_PLAYER, makeGameInfo());
    restored.restoreState(saved);

    const Player* alice = restored.getPlayer(*restored.findPlayerByName("alice"));
    ASSERT_NE(alice, nullptr);
    EXPECT_EQ(alice->getMapPosition().zone, MapZone::FARM);
    EXPECT_EQ(alice->getMapPosition().dungeonLevel, 0);
}

TEST(WorldPersistenceTest, RestoreRejectsAClockOrFarmAccumulatorOutOfRange) {
    const GameConfig config = makeTestConfig();
    GameWorld original(config, GameMode::SINGLE_PLAYER, makeGameInfo());
    const SaveData good = original.captureState();
    const float dayDuration = config.game.day_duration_seconds();

    const auto restoreWith = [&](auto mutate) {
        SaveData bad = good;
        mutate(bad);
        GameWorld world(config, GameMode::SINGLE_PLAYER, makeGameInfo());
        world.restoreState(bad);
    };

    EXPECT_THROW(restoreWith([](SaveData& d) { d.clock.dayTimeSeconds = -1.0f; }), SaveError);
    EXPECT_THROW(restoreWith([&](SaveData& d) { d.clock.dayTimeSeconds = dayDuration * 2; }),
                 SaveError);
    EXPECT_THROW(restoreWith([](SaveData& d) {
                     d.clock.dayTimeSeconds = std::numeric_limits<float>::quiet_NaN();
                 }),
                 SaveError);
    // Un acumulador gigante dejaría el loop de la granja girando por horas.
    EXPECT_THROW(restoreWith([](SaveData& d) { d.farm.hourAccumulatorSeconds = 1e30f; }),
                 SaveError);
    EXPECT_THROW(restoreWith([](SaveData& d) { d.farm.hourAccumulatorSeconds = -5.0f; }),
                 SaveError);
    EXPECT_NO_THROW(restoreWith([&](SaveData& d) { d.clock.dayTimeSeconds = dayDuration; }));
}

TEST(WorldPersistenceTest, RestoringACompletedCommunityCenterGivesAFinishedGame) {
    const GameConfig config = makeTestConfig();
    GameWorld original(config, GameMode::SINGLE_PLAYER, makeGameInfo());
    SaveData saved = original.captureState();
    for (BundleSave& bundle: saved.community.bundles) {
        bundle.completed = true;
    }

    GameWorld restored(config, GameMode::SINGLE_PLAYER, makeGameInfo());
    restored.restoreState(saved);

    EXPECT_TRUE(restored.getCommunityCenter().allCompleted());
    EXPECT_EQ(restored.getState(), GameState::FINISHED);
}

TEST(WorldPersistenceTest, RestoreRejectsInvalidData) {
    const GameConfig config = makeTestConfig();
    GameWorld original(config, GameMode::SINGLE_PLAYER, makeGameInfo());
    populate(original);
    const SaveData good = original.captureState();

    {
        SaveData bad = good;
        bad.players[0].inventory[0].item.quantity = 0;
        GameWorld world(config, GameMode::SINGLE_PLAYER, makeGameInfo());
        EXPECT_THROW(world.restoreState(bad), SaveError);
    }
    {
        SaveData bad = good;
        bad.players[0].inventory[0].slot = 200;
        GameWorld world(config, GameMode::SINGLE_PLAYER, makeGameInfo());
        EXPECT_THROW(world.restoreState(bad), SaveError);
    }
    {
        SaveData bad = good;
        bad.farm.tiles[0].crop = CropSave{1, 99, 0, 0, 0, 0, 0};  // especie inexistente
        GameWorld world(config, GameMode::SINGLE_PLAYER, makeGameInfo());
        EXPECT_THROW(world.restoreState(bad), SaveError);
    }
    {
        SaveData bad = good;
        bad.community.bundles[0].donated.push_back(1);  // no coincide con los requisitos
        GameWorld world(config, GameMode::SINGLE_PLAYER, makeGameInfo());
        EXPECT_THROW(world.restoreState(bad), SaveError);
    }
    {
        SaveData bad = good;
        bad.players.push_back(bad.players[0]);  // jugador repetido
        GameWorld world(config, GameMode::SINGLE_PLAYER, makeGameInfo());
        EXPECT_THROW(world.restoreState(bad), SaveError);
    }
    {
        SaveData bad = good;
        bad.game.mode = 9;
        GameWorld world(config, GameMode::SINGLE_PLAYER, makeGameInfo());
        EXPECT_THROW(world.restoreState(bad), SaveError);
    }
}

// -------------------------------------------------------------- Lobby + disco

class LobbyPersistenceTest: public SaveStoreTest {
protected:
    const GameConfig config = makeTestConfig();

    // Avanza el fin de día de la partida: el hook de guardado corre en el segundo tick.
    static void endTheDay(const std::shared_ptr<GameLoop>& game, uint16_t playerId) {
        ASSERT_TRUE(game->withPlayer(playerId,
                                     [](Player& player) { player.setReadyForNextDay(true); }));
        game->updateTick(0.0f);
        game->updateTick(0.0f);
    }
};

TEST_F(LobbyPersistenceTest, DayEndWritesTheSaveFile) {
    SaveStore store(dir);
    Lobby lobby(config, false, LobbyLimits{}, &store);
    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "granja", 4);
    ASSERT_EQ(created.code, GameResultCode::OK);
    EXPECT_FALSE(store.exists(created.inviteCode));

    endTheDay(lobby.getGameLoop(created.gameId), ALICE_ID);

    const std::optional<SaveData> saved = store.load(created.inviteCode);
    ASSERT_TRUE(saved.has_value());
    EXPECT_EQ(saved->inviteCode, created.inviteCode);
    EXPECT_EQ(saved->game.gameName, "granja");
    ASSERT_EQ(saved->players.size(), 1u);
    EXPECT_EQ(saved->players[0].name, "alice");
    ASSERT_EQ(saved->sessionTokens.size(), 1u);
    EXPECT_EQ(saved->sessionTokens[0].token, created.sessionToken);
}

TEST_F(LobbyPersistenceTest, SaveAllWritesEveryGame) {
    SaveStore store(dir);
    Lobby lobby(config, false, LobbyLimits{}, &store);
    const CreateGameResult first = lobby.createGame(ALICE_ID, "alice", "a", 4);
    const CreateGameResult second = lobby.createGame(BOB_ID, "bob", "b", 4);
    ASSERT_EQ(first.code, GameResultCode::OK);
    ASSERT_EQ(second.code, GameResultCode::OK);

    lobby.saveAll();

    EXPECT_TRUE(store.exists(first.inviteCode));
    EXPECT_TRUE(store.exists(second.inviteCode));
}

TEST_F(LobbyPersistenceTest, WithoutAStoreSaveAllDoesNothing) {
    Lobby lobby(config);
    ASSERT_EQ(lobby.createGame(ALICE_ID, "alice", "a", 4).code, GameResultCode::OK);

    EXPECT_NO_THROW(lobby.saveAll());
    EXPECT_FALSE(std::filesystem::exists(dir));
}

TEST_F(LobbyPersistenceTest, JoinWithASavedCodeLoadsTheGameAndReconnects) {
    SaveStore store(dir);
    CreateGameResult created;
    {
        Lobby first(config, false, LobbyLimits{}, &store);
        created = first.createGame(ALICE_ID, "alice", "granja", 4);
        ASSERT_EQ(created.code, GameResultCode::OK);
        first.getGameLoop(created.gameId)->withPlayer(ALICE_ID, [](Player& player) {
            player.addGoldenCoins(777);
        });
        first.saveAll();
    }

    Lobby second(config, false, LobbyLimits{}, &store);  // "reinicio": la descubre desde disco
    const std::vector<GameInfo> persistedGames = second.getListGames();
    ASSERT_EQ(persistedGames.size(), 1u);
    EXPECT_EQ(persistedGames[0].gameName, "granja");
    EXPECT_EQ(persistedGames[0].ownerName, "alice");
    EXPECT_EQ(persistedGames[0].currentPlayers, 0);

    const JoinGameResult joined =
            second.joinGame(created.inviteCode, NEW_CLIENT_ID, "alice", created.sessionToken);

    ASSERT_EQ(joined.code, GameResultCode::OK);
    const std::shared_ptr<GameLoop> game = second.getGameLoop(joined.gameId);
    ASSERT_NE(game, nullptr);
    EXPECT_EQ(game->getState(), GameState::ACTIVE);
    EXPECT_TRUE(game->isPlayerConnected(NEW_CLIENT_ID));
    const std::optional<Player> alice = game->getPlayerCopy(NEW_CLIENT_ID);
    ASSERT_TRUE(alice.has_value());
    EXPECT_EQ(alice->getName(), "alice");
    EXPECT_GE(alice->getGoldenCoins(), 777u);
    EXPECT_EQ(joined.sessionToken, created.sessionToken);
    EXPECT_EQ(second.getListGames().size(), 1u);
}

TEST_F(LobbyPersistenceTest, SavedCodeIsCaseInsensitive) {
    SaveStore store(dir);
    CreateGameResult created;
    {
        Lobby first(config, false, LobbyLimits{}, &store);
        created = first.createGame(ALICE_ID, "alice", "granja", 4);
        first.saveAll();
    }
    Lobby second(config, false, LobbyLimits{}, &store);
    std::string lower = created.inviteCode;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    EXPECT_EQ(second.joinGame(lower, NEW_CLIENT_ID, "alice", created.sessionToken).code,
              GameResultCode::OK);
}

TEST_F(LobbyPersistenceTest, WrongTokenOnASavedGameFailsAndDoesNotReloadTwice) {
    SaveStore store(dir);
    CreateGameResult created;
    {
        Lobby first(config, false, LobbyLimits{}, &store);
        created = first.createGame(ALICE_ID, "alice", "granja", 4);
        first.saveAll();
    }
    Lobby second(config, false, LobbyLimits{}, &store);

    EXPECT_EQ(second.joinGame(created.inviteCode, NEW_CLIENT_ID, "alice", "token-falso").code,
              GameResultCode::INVALID_SESSION);
    EXPECT_EQ(second.getListGames().size(), 1u);  // quedó cargada

    EXPECT_EQ(
            second.joinGame(created.inviteCode, NEW_CLIENT_ID, "alice", created.sessionToken).code,
            GameResultCode::OK);
    EXPECT_EQ(second.getListGames().size(), 1u);  // no se duplicó
}

TEST_F(LobbyPersistenceTest, LoadingRespectsTheGameLimit) {
    SaveStore store(dir);
    CreateGameResult created;
    {
        Lobby first(config, false, LobbyLimits{}, &store);
        created = first.createGame(ALICE_ID, "alice", "granja", 4);
        first.saveAll();
    }
    LobbyLimits limits;
    limits.maxGames = 1;
    Lobby second(config, false, limits, &store);
    ASSERT_EQ(second.createGame(BOB_ID, "bob", "otra", 4).code, GameResultCode::OK);

    EXPECT_EQ(
            second.joinGame(created.inviteCode, NEW_CLIENT_ID, "alice", created.sessionToken).code,
            GameResultCode::GAME_CREATION_FAILED);
    EXPECT_EQ(second.getListGames().size(), 2u);
}

TEST_F(LobbyPersistenceTest, CorruptSavedGameIsNotFoundAndTheFileIsKept) {
    std::filesystem::create_directories(dir);
    const std::string garbage = "esto no es toml = = [";
    writeFile(dir / "ABC234.toml", garbage);
    SaveStore store(dir);
    Lobby lobby(config, false, LobbyLimits{}, &store);

    EXPECT_EQ(lobby.joinGame("ABC234", NEW_CLIENT_ID, "alice", "x").code,
              GameResultCode::GAME_NOT_FOUND);
    EXPECT_TRUE(lobby.getListGames().empty());
    EXPECT_EQ(readFile(dir / "ABC234.toml"), garbage);
}

TEST_F(LobbyPersistenceTest, UnknownCodeWithNoSaveIsStillAnInvalidInviteCode) {
    SaveStore store(dir);
    Lobby lobby(config, false, LobbyLimits{}, &store);

    EXPECT_EQ(lobby.joinGame("ABC234", NEW_CLIENT_ID, "alice").code,
              GameResultCode::INVALID_INVITE_CODE);
    EXPECT_EQ(lobby.joinGame("../../etc", NEW_CLIENT_ID, "alice").code,
              GameResultCode::INVALID_INVITE_CODE);
}

TEST_F(LobbyPersistenceTest, NewGameNeverReusesAnInviteCodeSavedOnDisk) {
    SaveStore store(dir);
    SaveData onDisk = makeSampleSave();
    onDisk.inviteCode = "AAAAAA";
    ASSERT_TRUE(store.save(onDisk));
    Lobby lobby(config, false, LobbyLimits{}, &store);
    std::vector<std::string> codes = {"AAAAAA", "AAAAAA",
                                      "BBBBBB"};  // el sorteo repite el de disco
    std::size_t next = 0;
    lobby.setInviteCodeSource([&]() { return codes[std::min(next++, codes.size() - 1)]; });

    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "granja", 4);

    ASSERT_EQ(created.code, GameResultCode::OK);
    EXPECT_EQ(created.inviteCode, "BBBBBB");
    EXPECT_EQ(store.load("AAAAAA")->game.ownerName, "alice");  // el guardado viejo sigue intacto
}

TEST_F(LobbyPersistenceTest, EmptyGameIsSavedAndUnloadedFromMemory) {
    SaveStore store(dir);
    Lobby lobby(config, false, LobbyLimits{}, &store);
    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "granja", 4);
    ASSERT_EQ(created.code, GameResultCode::OK);
    lobby.getGameLoop(created.gameId)->withPlayer(ALICE_ID, [](Player& player) {
        player.addGoldenCoins(321);
    });

    ASSERT_EQ(lobby.quitGame(ALICE_ID), GameResultCode::OK);

    EXPECT_EQ(lobby.getGameLoop(created.gameId), nullptr);
    const std::vector<GameInfo> persistedGames = lobby.getListGames();
    ASSERT_EQ(persistedGames.size(), 1u);
    EXPECT_EQ(persistedGames[0].gameName, "granja");
    EXPECT_EQ(persistedGames[0].currentPlayers, 0);
    ASSERT_TRUE(store.exists(created.inviteCode));
    EXPECT_GE(store.load(created.inviteCode)->players[0].gold, 321u);  // se guardó el estado actual
}

TEST_F(LobbyPersistenceTest, UnloadedGamesFreeTheirSlotAndComeBackWithJoin) {
    SaveStore store(dir);
    LobbyLimits limits;
    limits.maxGames = 1;
    Lobby lobby(config, false, limits, &store);
    const CreateGameResult first = lobby.createGame(ALICE_ID, "alice", "granja", 4);
    ASSERT_EQ(lobby.quitGame(ALICE_ID), GameResultCode::OK);

    // El tope es 1: crear otra solo anda porque la vacía salió de memoria.
    const CreateGameResult second = lobby.createGame(BOB_ID, "bob", "otra", 4);
    ASSERT_EQ(second.code, GameResultCode::OK);
    ASSERT_EQ(lobby.quitGame(BOB_ID), GameResultCode::OK);

    const JoinGameResult back =
            lobby.joinGame(first.inviteCode, NEW_CLIENT_ID, "alice", first.sessionToken);
    ASSERT_EQ(back.code, GameResultCode::OK);
    EXPECT_TRUE(lobby.getGameLoop(back.gameId)->isPlayerConnected(NEW_CLIENT_ID));
}

TEST_F(LobbyPersistenceTest, GameWithOtherConnectedPlayersStaysLoaded) {
    SaveStore store(dir);
    Lobby lobby(config, false, LobbyLimits{}, &store);
    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "granja", 4);
    ASSERT_EQ(lobby.joinGame(created.inviteCode, BOB_ID, "bob").code, GameResultCode::OK);

    ASSERT_EQ(lobby.quitGame(ALICE_ID), GameResultCode::OK);

    EXPECT_NE(lobby.getGameLoop(created.gameId), nullptr);
}

TEST_F(LobbyPersistenceTest, GameIsKeptInMemoryWhenItCouldNotBeSaved) {
    writeFile(dir, "no soy una carpeta");  // guardar falla
    SaveStore store(dir);
    Lobby lobby(config, false, LobbyLimits{}, &store);
    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "granja", 4);
    ASSERT_EQ(lobby.quitGame(ALICE_ID), GameResultCode::OK);

    // Sin copia en disco, descargarla perdería el progreso.
    EXPECT_NE(lobby.getGameLoop(created.gameId), nullptr);
}

TEST_F(LobbyPersistenceTest, SaveFailureDoesNotStopTheGame) {
    // La "carpeta" de guardado es un archivo: no se puede crear.
    writeFile(dir, "no soy una carpeta");
    SaveStore store(dir);
    Lobby lobby(config, false, LobbyLimits{}, &store);
    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "granja", 4);
    ASSERT_EQ(created.code, GameResultCode::OK);
    const std::shared_ptr<GameLoop> game = lobby.getGameLoop(created.gameId);

    EXPECT_NO_THROW(endTheDay(game, ALICE_ID));
    EXPECT_NO_THROW(lobby.saveAll());

    EXPECT_EQ(game->getState(), GameState::ACTIVE);
    EXPECT_EQ(game->getCurrentDay(), 2u);
}
