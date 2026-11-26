#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>

#include "common/constants/model/CharacterAppearance.h"
#include "common/constants/model/EntityType.h"
#include "common/constants/model/ItemId.h"
#include "common/map/MapData.h"
#include "common/map/WorldLayout.h"
#include "server/gameMode.h"
#include "server/model/entities/enemy.h"
#include "server/model/entities/skull.h"
#include "server/model/gameWorld.h"
#include "server/model/map/gameMap.h"
#include "server/model/map/worldMapCatalog.h"
#include "server/model/merchants/marketCatalog.h"
#include "server/model/merchants/merchantCommandParser.h"
#include "server/model/merchants/tradeMessages.h"
#include "server/model/merchants/tradePriceResolver.h"
#include "tests/test_config.h"

// El servidor juega sobre el mundo que genera el editor (common/map/mundo_ejemplo.toml): estas
// pruebas comprueban que GameMap lo interpreta bien (colisión, puertas, zonas vecinas, puntos de
// interés) y que el mundo de una partida lo usa para ubicar jugadores, rocas y enemigos.

namespace {

const GameConfig& testConfig() {
    static const GameConfig config = makeTestConfig();
    return config;
}

std::shared_ptr<const WorldMap> exampleWorld() {
    static const std::shared_ptr<const WorldMap> world = [] {
        WorldMapCatalog catalog(testConfig().maps, testConfig().game.max_players);
        return catalog.get("mundo_ejemplo");
    }();
    return world;
}

MapPosition at(MapZone zone, float x, float y, uint8_t level = 0) {
    return MapPosition{{x, y}, zone, level};
}

}  // namespace

// ---------------------------------------------------------------- catálogo de mundos

TEST(WorldMapCatalogTest, RejectsIdsThatCouldEscapeTheMapsFolder) {
    WorldMapCatalog catalog(testConfig().maps, testConfig().game.max_players);
    EXPECT_THROW(catalog.get("../config/game"), MapLoadError);
    EXPECT_THROW(catalog.get("a/b"), MapLoadError);
    EXPECT_THROW(catalog.get("a.b"), MapLoadError);
    EXPECT_THROW(catalog.get(std::string(33, 'a')), MapLoadError);
}

TEST(WorldMapCatalogTest, RejectsAMapThatDoesNotExist) {
    WorldMapCatalog catalog(testConfig().maps, testConfig().game.max_players);
    EXPECT_THROW(catalog.get("no_existe"), MapLoadError);
}

TEST(WorldMapCatalogTest, EmptyAndDefaultIdsResolveToTheConfiguredDefaultMap) {
    WorldMapCatalog catalog(testConfig().maps, testConfig().game.max_players);
    EXPECT_EQ(catalog.resolveId(""), testConfig().maps.default_map);
    EXPECT_EQ(catalog.resolveId("default"), testConfig().maps.default_map);
    EXPECT_EQ(catalog.resolveId("otro"), "otro");
}

TEST(WorldMapCatalogTest, LoadsAndValidatesTheExampleWorldOnlyOnce) {
    WorldMapCatalog catalog(testConfig().maps, testConfig().game.max_players);
    const auto first = catalog.get("mundo_ejemplo");
    const auto second = catalog.get("mundo_ejemplo");
    ASSERT_NE(first, nullptr);
    EXPECT_EQ(first, second);
}

// ---------------------------------------------------------------- GameMap

TEST(GameMapTest, PointsOfInterestComeFromTheMarkersOfTheWorld) {
    const GameMap map(exampleWorld());

    EXPECT_EQ(map.getPoiPosition(PointOfInterest::PLAYER_BED).zone, MapZone::CABIN);
    EXPECT_EQ(map.getPoiPosition(PointOfInterest::MARKET_PIERRE).zone, MapZone::PIERRE_SHOP);
    EXPECT_EQ(map.getPoiPosition(PointOfInterest::MARKET_CLINT).zone, MapZone::CLINT_SHOP);
    EXPECT_EQ(map.getPoiPosition(PointOfInterest::MARKET_MARNIE).zone, MapZone::MARNIE_SHOP);
    EXPECT_EQ(map.getPoiPosition(PointOfInterest::MARKET_ROBIN).zone, MapZone::ROBIN_SHOP);
    EXPECT_EQ(map.getPoiPosition(PointOfInterest::COMMUNITY_CENTER_ENTRANCE).zone,
              MapZone::COMMUNITY_CENTER);
    EXPECT_EQ(map.getPoiPosition(PointOfInterest::FARM_HOUSE).zone, MapZone::FARM);
    EXPECT_EQ(map.getPoiPosition(PointOfInterest::DUNGEON_ENTRANCE).zone, MapZone::DUNGEON_LAND);
}

TEST(GameMapTest, SpawnAndHouseAndEntranceAreWalkable) {
    const GameMap map(exampleWorld());
    EXPECT_TRUE(map.isPositionWalkable(map.getPoiPosition(PointOfInterest::PLAYER_BED)));
    EXPECT_TRUE(map.isPositionWalkable(map.getPoiPosition(PointOfInterest::FARM_HOUSE)));
    EXPECT_TRUE(map.isPositionWalkable(map.getPoiPosition(PointOfInterest::DUNGEON_ENTRANCE)));
}

TEST(GameMapTest, CellsOutsideTheZoneAreNotWalkable) {
    const GameMap map(exampleWorld());
    EXPECT_FALSE(map.isPositionWalkable(at(MapZone::FARM, -0.5f, 5.5f)));
    EXPECT_FALSE(map.isPositionWalkable(at(MapZone::FARM, 5.5f, -0.5f)));
    EXPECT_FALSE(map.isPositionWalkable(at(MapZone::FARM, 1000.0f, 5.5f)));
    // La mazmorra no tiene nivel 0 ni nivel 11.
    EXPECT_FALSE(map.isPositionWalkable(at(MapZone::DUNGEON, 5.5f, 5.5f, 0)));
    EXPECT_FALSE(map.isPositionWalkable(at(MapZone::DUNGEON, 5.5f, 5.5f, 11)));
}

TEST(GameMapTest, ABlockedCellStopsTheStep) {
    const GameMap map(exampleWorld());
    // Frente a la primera cama de la cabaña: la cama (una celda arriba) está bloqueada.
    const MapPosition spawn = map.getPoiPosition(PointOfInterest::PLAYER_BED);
    EXPECT_FALSE(map.resolveStep(spawn, {spawn.position.x, spawn.position.y - 1.0f}).has_value());
}

TEST(GameMapTest, WalkingIntoTheCabinDoorEntersTheCabin) {
    const GameMap map(exampleWorld());
    const MapPosition outside = map.getPoiPosition(PointOfInterest::FARM_HOUSE);

    const auto step = map.resolveStep(outside, {outside.position.x, outside.position.y - 1.0f});

    ASSERT_TRUE(step.has_value());
    EXPECT_TRUE(step->throughPortal);
    EXPECT_EQ(step->destination.zone, MapZone::CABIN);
    // Aparece frente a la puerta de la cabaña, que es una celda caminable.
    EXPECT_TRUE(map.isPositionWalkable(step->destination));
}

TEST(GameMapTest, TheCabinDoorLeadsBackToTheFarm) {
    const GameMap map(exampleWorld());
    const MapPosition insideFront = at(MapZone::CABIN, 8.5f, 10.5f);

    const auto step = map.resolveStep(insideFront, {8.5f, 9.5f});

    ASSERT_TRUE(step.has_value());
    EXPECT_TRUE(step->throughPortal);
    EXPECT_EQ(step->destination.zone, MapZone::FARM);
    EXPECT_EQ(step->destination, map.getPoiPosition(PointOfInterest::FARM_HOUSE));
}

TEST(GameMapTest, WalkingOffTheEdgeOfTheFarmCrossesToTheNeighbouringZone) {
    const WorldMap& world = *exampleWorld();
    const GameMap map(exampleWorld());
    const Zone* farm = world.findZone(MapZone::FARM, 0);
    const Zone* pierre = world.findZone(MapZone::PIERRE_LAND, 0);
    ASSERT_NE(farm, nullptr);
    ASSERT_NE(pierre, nullptr);

    // Una fila donde se puede caminar a los dos lados del borde que comparten.
    int32_t row = -1;
    for (int32_t y = 0; y < farm->height && y < pierre->height; ++y) {
        if (isWalkableCell(*farm, farm->width - 1, y) && isWalkableCell(*pierre, 0, y)) {
            row = y;
            break;
        }
    }
    ASSERT_GE(row, 0) << "el mundo de ejemplo no tiene un paso entre la granja y la tienda";

    const float y = static_cast<float>(row) + 0.5f;
    const MapPosition edge = at(MapZone::FARM, static_cast<float>(farm->width) - 0.5f, y);
    const auto step = map.resolveStep(edge, {static_cast<float>(farm->width) + 0.25f, y});

    ASSERT_TRUE(step.has_value());
    EXPECT_FALSE(step->throughPortal);
    EXPECT_EQ(step->destination.zone, MapZone::PIERRE_LAND);
    EXPECT_FLOAT_EQ(step->destination.position.x, 0.25f);
    EXPECT_FLOAT_EQ(step->destination.position.y, y);
}

TEST(GameMapTest, TheEdgeOfAnInteriorIsAWall) {
    const GameMap map(exampleWorld());
    const MapPosition spawn = map.getPoiPosition(PointOfInterest::PLAYER_BED);
    EXPECT_FALSE(map.resolveStep(spawn, {-0.5f, spawn.position.y}).has_value());
}

TEST(GameMapTest, TheDungeonStairsLeadFromTheEntranceDownToLevelTwoAndBack) {
    const GameMap map(exampleWorld());

    const MapPosition entrance = map.getPoiPosition(PointOfInterest::DUNGEON_ENTRANCE);
    const auto down = map.resolveStep(entrance, {entrance.position.x, entrance.position.y - 1.0f});
    ASSERT_TRUE(down.has_value());
    EXPECT_EQ(down->destination.zone, MapZone::DUNGEON);
    EXPECT_EQ(down->destination.dungeonLevel, 1);

    // En el nivel 1 la escalera de la derecha lleva al nivel 2.
    const auto level2 = map.resolveStep(at(MapZone::DUNGEON, 27.5f, 17.5f, 1), {27.5f, 16.5f});
    ASSERT_TRUE(level2.has_value());
    EXPECT_EQ(level2->destination.dungeonLevel, 2);

    // Y la escalera de la izquierda del nivel 1 vuelve a la entrada de la mazmorra.
    const auto up = map.resolveStep(down->destination, {3.5f, 16.5f});
    ASSERT_TRUE(up.has_value());
    EXPECT_EQ(up->destination, entrance);
}

// ---------------------------------------------------------------- GameWorld sobre el mundo

TEST(GameWorldMapTest, PlayersStartInTheCabinAndWalkOutThroughTheDoor) {
    GameInfo info;
    info.maxPlayers = 4;
    info.mapId = "mundo_ejemplo";
    GameWorld world(testConfig(), GameMode::SINGLE_PLAYER, info, exampleWorld());

    ASSERT_TRUE(world.addPlayer(1, "ana"));
    ASSERT_NE(world.getPlayer(1), nullptr);
    EXPECT_EQ(world.getPlayer(1)->getMapPosition().zone, MapZone::CABIN);

    // Frente a la puerta de la cabaña, caminando hacia arriba: a los pocos pasos sale a la granja.
    world.getPlayer(1)->setMapPosition(at(MapZone::CABIN, 8.5f, 10.5f));
    for (int i = 0; i < 8 && world.getPlayer(1)->getMapPosition().zone == MapZone::CABIN; ++i) {
        world.movePlayer(1, 0.0f, -1.0f, 0.05f);
    }

    EXPECT_EQ(world.getPlayer(1)->getMapPosition().zone, MapZone::FARM);
    EXPECT_EQ(world.getPlayer(1)->getMapPosition(),
              world.getGameMap().getPoiPosition(PointOfInterest::FARM_HOUSE));
}

TEST(GameWorldMapTest, DungeonRocksAndEnemiesAppearOnWalkableCells) {
    GameInfo info;
    info.maxPlayers = 4;
    info.mapId = "mundo_ejemplo";
    GameWorld world(testConfig(), GameMode::SINGLE_PLAYER, info, exampleWorld());
    const GameMap& map = world.getGameMap();

    for (uint8_t level = DUNGEON_MIN_LEVEL; level <= DUNGEON_MAX_LEVEL; ++level) {
        const DungeonLevel& dungeonLevel = world.getDungeon().getLevel(level);
        for (const RockNode& rock: dungeonLevel.getRocks()) {
            EXPECT_TRUE(map.isPositionWalkable(
                    at(MapZone::DUNGEON, rock.getPosition().x, rock.getPosition().y, level)))
                    << "roca fuera de lugar en el nivel " << static_cast<int>(level);
        }
        for (const auto& enemy: dungeonLevel.getEnemies()) {
            EXPECT_TRUE(map.isPositionWalkable(
                    at(MapZone::DUNGEON, enemy->getPosition().x, enemy->getPosition().y, level)))
                    << "enemigo fuera de lugar en el nivel " << static_cast<int>(level);
        }
    }
}


TEST(GameWorldMapTest, IdleEnemyPatrolsHorizontallyAndTurnsAtLimits) {
    GameInfo info;
    info.maxPlayers = 4;
    info.mapId = "mundo_ejemplo";
    GameWorld world(testConfig(), GameMode::SINGLE_PLAYER, info, exampleWorld());
    ASSERT_TRUE(world.addPlayer(1, "ana"));
    world.activate();

    // Fila libre del nivel 1, lejos del jugador que sigue en la cabaña.
    DungeonLevel& dungeon = world.getDungeon().getLevel(1);
    dungeon.clearEnemies();
    dungeon.clearRocks();
    dungeon.clearTraps();
    const Position start{4.5F, 3.5F};
    Enemy* enemy = dungeon.addEnemy(std::make_unique<Enemy>(
            1, EnemyType::SKELETON, start, testConfig().enemies.at(EnemyType::SKELETON)));
    bool movedLeft = false;
    bool movedRight = false;
    Position previous = start;
    for (int i = 0; i < 100; ++i) {
        world.updateTick(0.05F);
        const Position current = enemy->getPosition();
        movedLeft |= current.x < previous.x;
        movedRight |= current.x > previous.x;
        EXPECT_FLOAT_EQ(current.y, start.y);
        EXPECT_GE(current.x, start.x - 2.0F);
        EXPECT_LE(current.x, start.x + 2.0F);
        EXPECT_TRUE(world.getGameMap().isPositionWalkable(
                at(MapZone::DUNGEON, current.x, current.y, 1)));
        previous = current;
    }
    EXPECT_TRUE(movedLeft);
    EXPECT_TRUE(movedRight);
}

TEST(GameWorldMapTest, EnemyPatrolReversesAtWallAndStillChasesNearbyPlayer) {
    GameInfo info;
    info.maxPlayers = 4;
    info.mapId = "mundo_ejemplo";
    GameWorld world(testConfig(), GameMode::SINGLE_PLAYER, info, exampleWorld());
    ASSERT_TRUE(world.addPlayer(1, "ana"));
    world.activate();

    DungeonLevel& dungeon = world.getDungeon().getLevel(1);
    dungeon.clearEnemies();
    dungeon.clearRocks();
    dungeon.clearTraps();
    // En la fila 1, la celda x=8 es una pared.
    const Position start{7.5F, 1.5F};
    Enemy* enemy = dungeon.addEnemy(std::make_unique<Enemy>(
            1, EnemyType::SKELETON, start, testConfig().enemies.at(EnemyType::SKELETON)));
    bool reversed = false;
    for (int i = 0; i < 20; ++i) {
        world.updateTick(0.05F);
        const Position current = enemy->getPosition();
        reversed |= current.x < start.x;
        EXPECT_LT(current.x, 8.0F);
        EXPECT_FLOAT_EQ(current.y, start.y);
        EXPECT_TRUE(world.getGameMap().isPositionWalkable(
                at(MapZone::DUNGEON, current.x, current.y, 1)));
    }
    EXPECT_TRUE(reversed);

    // Se conserva el comportamiento de combate al acercarse un jugador.
    enemy->setPosition(start);
    enemy->resetPatrolOrigin();
    world.getPlayer(1)->setMapPosition(at(MapZone::DUNGEON, 4.5F, 1.5F, 1));
    world.updateTick(0.05F);
    EXPECT_LT(enemy->getPosition().x, start.x);
}


TEST(GameWorldMapTest, SkullFiresVisibleProjectileThatOnlyDamagesOnImpact) {
    GameInfo info;
    info.maxPlayers = 4;
    info.mapId = "mundo_ejemplo";
    GameWorld world(testConfig(), GameMode::SINGLE_PLAYER, info, exampleWorld());
    ASSERT_TRUE(world.addPlayer(1, "ana"));
    world.activate();
    DungeonLevel& level = world.getDungeon().getLevel(1);
    level.clearEnemies();
    level.clearRocks();
    level.clearTraps();
    const auto& stats = testConfig().enemies.at(EnemyType::SKULL_BLUE_FLAME);
    level.addEnemy(
            std::make_unique<Skull>(100, EnemyType::SKULL_BLUE_FLAME, Position{3.5F, 3.5F}, stats));
    Player* player = world.getPlayer(1);
    ASSERT_NE(player, nullptr);
    player->setMapPosition(at(MapZone::DUNGEON, 6.5F, 3.5F, 1));
    const float health = player->getHealth();
    world.updateTick(0.05F);
    EXPECT_FLOAT_EQ(player->getHealth(), health);
    ASSERT_EQ(level.getProjectiles().size(), 1U);
    const Snapshot snapshot = world.makeSnapshot();
    const bool visible =
            std::any_of(snapshot.entities.begin(), snapshot.entities.end(), [](const auto& entity) {
                return entity.entityType == static_cast<uint8_t>(EntityType::PROJECTILE) &&
                       entity.dungeonLevel == 1;
            });
    EXPECT_TRUE(visible);
    for (int i = 0; i < 14; ++i) {
        world.updateTick(0.05F);
    }
    EXPECT_FLOAT_EQ(player->getHealth(), health - stats.damage);
    EXPECT_TRUE(level.getProjectiles().empty());
}

TEST(GameWorldMapTest, SkullProjectileDoesNotCrossLevels) {
    GameInfo info;
    info.maxPlayers = 4;
    info.mapId = "mundo_ejemplo";
    GameWorld world(testConfig(), GameMode::SINGLE_PLAYER, info, exampleWorld());
    ASSERT_TRUE(world.addPlayer(1, "ana"));
    world.activate();
    DungeonLevel& level = world.getDungeon().getLevel(1);
    level.clearEnemies();
    level.clearRocks();
    level.clearTraps();
    const auto& stats = testConfig().enemies.at(EnemyType::SKULL_GREEN_FLAME);
    Enemy* skull = level.addEnemy(std::make_unique<Skull>(100, EnemyType::SKULL_GREEN_FLAME,
                                                          Position{3.5F, 3.5F}, stats));
    Player* player = world.getPlayer(1);
    ASSERT_NE(player, nullptr);
    const float health = player->getHealth();
    ASSERT_TRUE(level.launchSkullProjectile(*skull, {6.5F, 3.5F}, 6.0F));
    // El jugador está en otro nivel, aunque coincida su posición local con el disparo.
    world.getDungeon().getLevel(2).clearEnemies();
    world.getDungeon().getLevel(2).clearTraps();
    player->setMapPosition(at(MapZone::DUNGEON, 6.5F, 3.5F, 2));
    for (int i = 0; i < 25; ++i) {
        world.updateTick(0.05F);
    }
    EXPECT_FLOAT_EQ(player->getHealth(), health);
    EXPECT_TRUE(level.getProjectiles().empty());
}

TEST(GameWorldMapTest, SkullProjectileCanBeDodgedAndStopsAtWall) {
    GameInfo info;
    info.maxPlayers = 4;
    info.mapId = "mundo_ejemplo";
    GameWorld world(testConfig(), GameMode::SINGLE_PLAYER, info, exampleWorld());
    ASSERT_TRUE(world.addPlayer(1, "ana"));
    world.activate();
    DungeonLevel& level = world.getDungeon().getLevel(1);
    level.clearEnemies();
    level.clearRocks();
    level.clearTraps();
    const auto& stats = testConfig().enemies.at(EnemyType::SKULL_GREEN_FLAME);
    // Una calavera fuera del listado permite probar un solo disparo, sin nuevos ataques.
    const Skull skull(100, EnemyType::SKULL_GREEN_FLAME, {3.5F, 3.5F}, stats);
    Player* player = world.getPlayer(1);
    ASSERT_NE(player, nullptr);
    const float health = player->getHealth();
    ASSERT_TRUE(level.launchSkullProjectile(skull, {6.5F, 3.5F}, 6.0F));
    player->setMapPosition(at(MapZone::DUNGEON, 6.5F, 4.5F, 1));
    for (int i = 0; i < 25; ++i) {
        world.updateTick(0.05F);
    }
    EXPECT_FLOAT_EQ(player->getHealth(), health);
    EXPECT_TRUE(level.getProjectiles().empty());

    // La pared de la fila 1 en x=8 bloquea el disparo hacia un jugador en x=9.
    const Skull behindWall(101, EnemyType::SKULL_GREEN_FLAME, {7.5F, 1.5F}, stats);
    ASSERT_TRUE(level.launchSkullProjectile(behindWall, {9.5F, 1.5F}, 6.0F));
    player->setMapPosition(at(MapZone::DUNGEON, 9.5F, 1.5F, 1));
    world.updateTick(0.2F);
    EXPECT_TRUE(level.getProjectiles().empty());
    EXPECT_FLOAT_EQ(player->getHealth(), health);
}

TEST(GameWorldMapTest, DungeonTreasureCanOnlyBeClaimedOnceAndNearby) {
    GameInfo info;
    info.maxPlayers = 4;
    info.mapId = "mundo_ejemplo";
    GameWorld world(testConfig(), GameMode::SINGLE_PLAYER, info, exampleWorld());
    ASSERT_TRUE(world.addPlayer(1, "ana"));
    ASSERT_TRUE(world.addPlayer(2, "beto"));
    world.activate();
    const auto& treasures = world.getDungeon().getLevel(1).getTreasures();
    ASSERT_FALSE(treasures.empty());
    const auto chest = treasures.front();
    ASSERT_GT(chest.gold, 0U);
    Player* first = world.getPlayer(1);
    Player* second = world.getPlayer(2);
    const uint32_t gold = first->getGoldenCoins();
    const uint32_t secondGold = second->getGoldenCoins();
    first->setMapPosition(at(MapZone::DUNGEON, chest.position.x + 10.0F, chest.position.y, 1));
    EXPECT_FALSE(world.interactWithChest(1, chest.id, 0, 0, 1, false));
    first->setMapPosition(at(MapZone::DUNGEON, chest.position.x, chest.position.y, 1));
    second->setMapPosition(first->getMapPosition());
    EXPECT_FALSE(world.interactWithChest(1, chest.id, 0, 0, 1, true));
    EXPECT_TRUE(world.interactWithChest(1, chest.id, 0, 0, 1, false));
    EXPECT_EQ(first->getGoldenCoins(), gold + chest.gold);
    EXPECT_FALSE(world.interactWithChest(1, chest.id, 0, 0, 1, false));
    EXPECT_FALSE(world.interactWithChest(2, chest.id, 0, 0, 1, false));
    EXPECT_EQ(second->getGoldenCoins(), secondGold);
    const auto snapshot = world.makeSnapshot();
    const bool open = std::any_of(
            snapshot.entities.begin(), snapshot.entities.end(), [&chest](const auto& entity) {
                return entity.entityType == static_cast<uint8_t>(EntityType::DUNGEON_CHEST) &&
                       entity.id == chest.id && entity.dungeonLevel == 1 && entity.state == 1;
            });
    EXPECT_TRUE(open);
}

TEST(GameWorldMapTest, DungeonTrapsAreTimedAndDamageOncePerCycle) {
    GameInfo info;
    info.maxPlayers = 4;
    info.mapId = "mundo_ejemplo";
    GameWorld world(testConfig(), GameMode::SINGLE_PLAYER, info, exampleWorld());
    ASSERT_TRUE(world.addPlayer(1, "ana"));
    world.activate();
    DungeonLevel& level = world.getDungeon().getLevel(1);
    level.clearEnemies();
    ASSERT_FALSE(level.getTraps().empty());
    const auto trap = level.getTraps().front();
    Player* player = world.getPlayer(1);
    const float health = player->getHealth();
    const float damage = trap.type == DungeonTrapType::SPIKES ? 10.0F : 15.0F;
    player->setMapPosition(at(MapZone::DUNGEON, trap.position.x, trap.position.y, 1));
    level.forEachTrap([](DungeonTrap& t) { t.phase = 0.0F; });
    world.updateTick(0.5F);
    EXPECT_FLOAT_EQ(player->getHealth(), health);
    level.forEachTrap([](DungeonTrap& t) { t.phase = 2.6F; });
    world.updateTick(0.1F);
    EXPECT_FLOAT_EQ(player->getHealth(), health);
    world.updateTick(0.4F);
    EXPECT_FLOAT_EQ(player->getHealth(), health - damage);
    world.updateTick(0.1F);
    EXPECT_FLOAT_EQ(player->getHealth(), health - damage);
    world.updateTick(0.9F);
    EXPECT_FLOAT_EQ(player->getHealth(), health - damage);
    level.forEachTrap([](DungeonTrap& t) { t.phase = 2.9F; });
    world.updateTick(0.2F);
    EXPECT_FLOAT_EQ(player->getHealth(), health - 2.0F * damage);
}

TEST(GameWorldMapTest, DungeonHazardsSpawnOnFloorAndFlamesAreAttachedToWalls) {
    GameInfo info;
    info.maxPlayers = 4;
    info.mapId = "mundo_ejemplo";
    GameWorld world(testConfig(), GameMode::SINGLE_PLAYER, info, exampleWorld());
    const GameMap& map = world.getGameMap();
    for (uint8_t number = DUNGEON_MIN_LEVEL; number <= DUNGEON_MAX_LEVEL; ++number) {
        const DungeonLevel& level = world.getDungeon().getLevel(number);
        ASSERT_FALSE(level.getTreasures().empty());
        ASSERT_FALSE(level.getTraps().empty());
        for (const auto& chest: level.getTreasures()) {
            EXPECT_TRUE(map.isPositionWalkable({chest.position, MapZone::DUNGEON, number}));
        }
        for (const auto& trap: level.getTraps()) {
            EXPECT_TRUE(map.isPositionWalkable({trap.position, MapZone::DUNGEON, number}));
            if (trap.type == DungeonTrapType::FLAME_DOWN) {
                EXPECT_FALSE(map.isPositionWalkable(
                        at(MapZone::DUNGEON, trap.position.x, trap.position.y - 1.0F, number)));
            } else if (trap.type == DungeonTrapType::FLAME_RIGHT) {
                EXPECT_FALSE(map.isPositionWalkable(
                        at(MapZone::DUNGEON, trap.position.x - 1.0F, trap.position.y, number)));
            }
        }
    }
}

TEST(CharacterPresetsTest, TributeAppearanceIsRecognizedWithoutChangingTheProtocol) {
    EXPECT_TRUE(CharacterPresets::isIndioSolari(CharacterPresets::INDIO_SOLARI));
    EXPECT_FALSE(CharacterPresets::isIndioSolari(CharacterAppearance{}));
    CharacterAppearance edited = CharacterPresets::INDIO_SOLARI;
    edited.shirtIndex = 1;
    EXPECT_FALSE(CharacterPresets::isIndioSolari(edited));
}

TEST(ChestShopTest, TargetedQuoteUsesCurrentPriceAndDailyAvailability) {
    const auto command = MerchantCommandParser::parse("/consultar_cofre");
    ASSERT_TRUE(command.has_value());
    EXPECT_EQ(command->type, MerchantCommandType::CONSULT_CATALOG);
    EXPECT_EQ(command->product, "cofre");
    EXPECT_FALSE(MerchantCommandParser::parse("/consultar_cofre extra").has_value());
    const auto catalog = MerchantCommandParser::parse("/consultar_catalogo");
    ASSERT_TRUE(catalog.has_value());
    EXPECT_TRUE(catalog->product.empty());

    GameConfig config;
    config.prices["chest"].buy_price = 100;
    config.prices["chair"].buy_price = 30;
    TradePriceResolver prices(config);
    const Merchant robin = MarketCatalog::robin(1);
    EXPECT_EQ(catalogMessage(robin, prices, command->product),
              "Catálogo de Robin:\n- cofre (Cofre): comprás a 100 monedas.");
    EXPECT_NE(catalogMessage(robin, prices).find("silla"), std::string::npos);
    prices.setModifiers(0.5F, 2.0F);
    EXPECT_EQ(catalogMessage(robin, prices, command->product),
              "Catálogo de Robin:\n- cofre (Cofre): comprás a 50 monedas.");
    EXPECT_EQ(catalogMessage(MarketCatalog::robin(2), prices, command->product),
              "Catálogo de Robin:\nNo hay productos disponibles.");
}

TEST(GameWorldMapTest, RobinChestQuoteAndPurchaseUseExistingMerchantCommands) {
    GameInfo info;
    info.maxPlayers = 4;
    info.mapId = "mundo_ejemplo";
    GameWorld world(testConfig(), GameMode::SINGLE_PLAYER, info, exampleWorld());
    ASSERT_TRUE(world.addPlayer(1, "ana", CharacterPresets::INDIO_SOLARI));
    world.activate();
    Player* player = world.getPlayer(1);
    ASSERT_NE(player, nullptr);
    EXPECT_TRUE(CharacterPresets::isIndioSolari(player->getAppearance()));
    player->setMapPosition(world.getGameMap().getPoiPosition(PointOfInterest::MARKET_ROBIN));
    player->addGoldenCoins(1000);
    const uint32_t gold = player->getGoldenCoins();
    const uint16_t chestId = static_cast<uint16_t>(ItemId::CHEST);
    const uint32_t previousChests = player->countItem(chestId);
    ASSERT_TRUE(world.interactWithNpc(1, PointOfInterest::MARKET_ROBIN));
    world.takePendingChats();
    ASSERT_TRUE(world.sendNpcChat(1, "/consultar_cofre"));
    const auto quote = world.takePendingChats();
    ASSERT_EQ(quote.size(), 1u);
    EXPECT_NE(quote.front().dto.text.find("- cofre (Cofre): comprás a "), std::string::npos);
    const auto price = testConfig().prices.at("chest").buy_price;
    ASSERT_TRUE(price.has_value());
    ASSERT_TRUE(world.sendNpcChat(1, "/comprar cofre 2"));
    const auto result = world.takePendingChats();
    ASSERT_EQ(result.size(), 1u);
    EXPECT_NE(result.front().dto.text.find("Compraste 2 x Cofre"), std::string::npos);
    EXPECT_EQ(player->countItem(chestId), previousChests + 2);
    EXPECT_EQ(player->getGoldenCoins(), gold - 2 * *price);
}
