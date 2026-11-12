#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <optional>

#include "common/config/game_config.h"
#include "common/constants/model/AnimalType.h"
#include "common/constants/model/BundleId.h"
#include "common/constants/model/EnemyType.h"
#include "common/constants/model/MapZone.h"
#include "common/constants/model/QualityLevel.h"
#include "common/items/ItemId.h"
#include "server/model/community/communityCenter.h"
#include "server/model/entities/item.h"
#include "server/model/entities/player.h"
#include "server/model/entities/skull.h"
#include "server/model/gameWorld.h"
#include "server/model/items/itemFactory.h"
#include "server/model/merchants/tradePriceResolver.h"
#include "tests/test_config.h"

namespace {

constexpr uint8_t CROPS_PER_ITEM_REQUIRED = 3;
constexpr uint8_t COAL_REQUIRED = 10;
constexpr uint8_t LAPIS_REQUIRED = 7;
constexpr uint8_t SILVER_REQUIRED = 5;
constexpr uint8_t GOLD_REQUIRED = 3;
constexpr uint8_t MILK_REQUIRED = 5;
constexpr uint8_t EGGS_REQUIRED = 10;
constexpr uint8_t COW_REWARD_COUNT = 1;
constexpr uint8_t CHICKEN_REWARD_COUNT = 2;
constexpr uint8_t COW_FARM_CAP = 5;
constexpr uint8_t CHICKEN_FARM_CAP = 10;
constexpr uint8_t ORC_HORDE_KILLS_REQUIRED = 4;
constexpr uint8_t LEVEL_ONE = 1;
constexpr uint8_t LEVEL_TWO = 2;
constexpr uint8_t LEVEL_THREE = 3;
constexpr uint8_t LEVEL_FOUR = 4;
constexpr uint8_t FARM_DUNGEON_LEVEL = 0;
constexpr uint16_t PLAYER_ALICE_ID = 1;
constexpr uint16_t PLAYER_BOB_ID = 2;
constexpr uint16_t VAMPIRE_A_ID = 10;
constexpr uint16_t VAMPIRE_B_ID = 11;
constexpr uint16_t ORC_HORDE_A = 5;
constexpr uint16_t ORC_HORDE_B = 6;
constexpr uint16_t ORC_HORDE_C = 7;
constexpr uint16_t ORC_HORDE_D = 9;
constexpr uint16_t SKULL_ENEMY_ID = 100;
constexpr uint8_t AVAILABLE_QUANTITY = 10;
constexpr uint8_t LARGE_AVAILABLE_QUANTITY = 100;
constexpr uint32_t CROP_SEED_REWARD_QUANTITY = 5;
constexpr uint32_t METALS_REWARD_GOLD = 500;
constexpr uint32_t MONEY_REQUIRED = 10000;
constexpr uint32_t FULL_FARM_ANIMAL_COMPENSATION = 120;
constexpr uint32_t STRAWBERRY_SEED_BUY_PRICE = 10;
constexpr uint32_t STRAWBERRY_BASE_SELL_PRICE = 25;
constexpr uint32_t STRAWBERRY_SEED_DISCOUNTED_BUY_PRICE = 5;
constexpr uint32_t STRAWBERRY_DOUBLED_SELL_PRICE = 50;
constexpr float MARKET_REWARD_BUY_MULTIPLIER = 0.5f;
constexpr float MARKET_REWARD_SELL_MULTIPLIER = 2.0f;
constexpr float COMBAT_REWARD_MULTIPLIER = 1.25f;
constexpr float TICK_SECONDS = 0.016f;
constexpr uint32_t SECOND_DAY = 2;
constexpr uint32_t THIRD_DAY = 3;
constexpr float COMMUNITY_CENTER_X = 400.0f;
constexpr float COMMUNITY_CENTER_Y = 150.0f;
constexpr float BED_X = 105.0f;
constexpr float BED_Y = 105.0f;
constexpr float DUNGEON_START_X = 10.0f;
constexpr float DUNGEON_START_Y = 10.0f;
constexpr float FARM_ANIMAL_X_SPACING = 10.0f;
constexpr float FARM_ANIMAL_Y = 10.0f;
constexpr float FARM_CHICKEN_Y = 20.0f;

std::optional<uint8_t> findSlot(const Player& player, ItemId itemId, QualityLevel quality) {
    for (uint8_t slot = 0; slot < INVENTORY_CAPACITY; ++slot) {
        const auto stack = player.getInventorySlot(slot);
        if (stack.has_value() && stack->item.id == static_cast<uint16_t>(itemId) &&
            stack->item.quality == quality) {
            return slot;
        }
    }
    return std::nullopt;
}

bool addItem(Player& player, ItemId itemId, QualityLevel quality, uint8_t quantity) {
    const auto item = ItemFactory::createFromCatalog(static_cast<uint16_t>(itemId), quality);
    if (!item.has_value()) {
        return false;
    }
    return player.addItem(ItemStack{*item, quantity});
}

bool donate(GameWorld& world, uint16_t playerId, BundleId bundle, ItemId itemId,
            QualityLevel quality, uint8_t quantity) {
    const Player* player = world.getPlayer(playerId);
    if (player == nullptr) {
        return false;
    }
    const auto slot = findSlot(*player, itemId, quality);
    if (!slot.has_value()) {
        return false;
    }
    return world.donateBundleItem(playerId, bundle, *slot, quantity);
}

void moveToCommunityCenter(GameWorld& world, uint16_t playerId) {
    ASSERT_TRUE(world.changePlayerZone(playerId, {{COMMUNITY_CENTER_X, COMMUNITY_CENTER_Y},
                                                  MapZone::COMMUNITY_CENTER,
                                                  FARM_DUNGEON_LEVEL}));
}

void completeItemBundle(CommunityCenter& center, BundleId id) {
    const BundleState& state = center.getBundle(id);
    for (const BundleRequirement& requirement: state.requirements) {
        const BundleDonation donation = center.donateItem(
                id, requirement.itemId, requirement.minimumQuality, requirement.required);
        ASSERT_TRUE(donation.accepted);
    }
}

void completeCombatBundle(CommunityCenter& center) {
    center.registerSkeletonKill(LEVEL_ONE);
    center.registerSkeletonKill(LEVEL_TWO);
    center.registerSkeletonKill(LEVEL_THREE);
    center.registerVampireKill(LEVEL_ONE, VAMPIRE_A_ID, VAMPIRE_B_ID, EnemyType::VAMPIRE_MALE);
    center.registerVampireKill(LEVEL_ONE, VAMPIRE_B_ID, VAMPIRE_A_ID, EnemyType::VAMPIRE_FEMALE);
    for (uint8_t i = 0; i < ORC_HORDE_KILLS_REQUIRED; ++i) {
        center.registerOrcKill(ORC_HORDE_C);
    }
    center.registerSkullSurvived();
}

}  // namespace

TEST(CommunityCenterBundleTest, CropsRequireIncredibleOrPerfectQuality) {
    CommunityCenter center;

    EXPECT_EQ(center.acceptedItemQuantity(BundleId::CROPS, ItemId::STRAWBERRY, QualityLevel::GOOD,
                                          AVAILABLE_QUANTITY),
              0);
    EXPECT_EQ(center.acceptedItemQuantity(BundleId::CROPS, ItemId::STRAWBERRY,
                                          QualityLevel::INCREDIBLE, AVAILABLE_QUANTITY),
              CROPS_PER_ITEM_REQUIRED);
    EXPECT_EQ(center.acceptedItemQuantity(BundleId::CROPS, ItemId::STRAWBERRY,
                                          QualityLevel::PERFECT, AVAILABLE_QUANTITY),
              CROPS_PER_ITEM_REQUIRED);

    const BundleDonation first = center.donateItem(
            BundleId::CROPS, ItemId::STRAWBERRY, QualityLevel::INCREDIBLE, CROPS_PER_ITEM_REQUIRED);
    EXPECT_TRUE(first.accepted);
    EXPECT_EQ(first.consumed, CROPS_PER_ITEM_REQUIRED);
    EXPECT_FALSE(first.event.completedBundle);
    EXPECT_EQ(center.getBundle(BundleId::CROPS).progress, CROPS_PER_ITEM_REQUIRED);
}

TEST(CommunityCenterBundleTest, CropsCompleteAfterAllRequiredCrops) {
    CommunityCenter center;

    EXPECT_TRUE(center.donateItem(BundleId::CROPS, ItemId::STRAWBERRY, QualityLevel::INCREDIBLE,
                                  CROPS_PER_ITEM_REQUIRED)
                        .accepted);
    EXPECT_TRUE(center.donateItem(BundleId::CROPS, ItemId::GREEN_ONION, QualityLevel::INCREDIBLE,
                                  CROPS_PER_ITEM_REQUIRED)
                        .accepted);
    EXPECT_TRUE(center.donateItem(BundleId::CROPS, ItemId::POTATO, QualityLevel::PERFECT,
                                  CROPS_PER_ITEM_REQUIRED)
                        .accepted);
    const BundleDonation last = center.donateItem(
            BundleId::CROPS, ItemId::PUMPKIN, QualityLevel::INCREDIBLE, CROPS_PER_ITEM_REQUIRED);

    EXPECT_TRUE(last.accepted);
    EXPECT_TRUE(last.event.completedBundle);
    EXPECT_TRUE(center.isCompleted(BundleId::CROPS));
}

TEST(CommunityCenterBundleTest, MetalsRequireExactQuantities) {
    CommunityCenter center;

    EXPECT_EQ(center.acceptedItemQuantity(BundleId::METALS, ItemId::COAL, QualityLevel::BASE,
                                          LARGE_AVAILABLE_QUANTITY),
              COAL_REQUIRED);
    EXPECT_TRUE(center.donateItem(BundleId::METALS, ItemId::COAL, QualityLevel::BASE, COAL_REQUIRED)
                        .accepted);
    EXPECT_TRUE(
            center.donateItem(BundleId::METALS, ItemId::LAPIS, QualityLevel::BASE, LAPIS_REQUIRED)
                    .accepted);
    EXPECT_TRUE(
            center.donateItem(BundleId::METALS, ItemId::SILVER, QualityLevel::BASE, SILVER_REQUIRED)
                    .accepted);
    const BundleDonation last =
            center.donateItem(BundleId::METALS, ItemId::GOLD, QualityLevel::BASE, GOLD_REQUIRED);

    EXPECT_TRUE(last.event.completedBundle);
    EXPECT_TRUE(center.isCompleted(BundleId::METALS));
}

TEST(CommunityCenterBundleTest, SkeletonSetRequiresThreeConsecutiveLevels) {
    CommunityCenter center;

    center.registerSkeletonKill(LEVEL_ONE);
    center.registerSkeletonKill(LEVEL_TWO);
    EXPECT_EQ(center.getBundle(BundleId::COMBAT).progress, 0);
    center.registerSkeletonKill(LEVEL_FOUR);
    EXPECT_EQ(center.getBundle(BundleId::COMBAT).progress, 0);
    center.registerSkeletonKill(LEVEL_THREE);
    EXPECT_EQ(center.getBundle(BundleId::COMBAT).progress, 1);
}

TEST(CommunityCenterBundleTest, VampireSetRequiresBothMembersInSameLevel) {
    CommunityCenter center;

    center.registerVampireKill(LEVEL_ONE, VAMPIRE_A_ID, VAMPIRE_B_ID, EnemyType::VAMPIRE_MALE);
    EXPECT_EQ(center.getBundle(BundleId::COMBAT).progress, 0);
    center.registerVampireKill(LEVEL_TWO, VAMPIRE_B_ID, VAMPIRE_A_ID, EnemyType::VAMPIRE_FEMALE);
    EXPECT_EQ(center.getBundle(BundleId::COMBAT).progress, 0);
    center.registerVampireKill(LEVEL_ONE, VAMPIRE_B_ID, VAMPIRE_A_ID, EnemyType::VAMPIRE_FEMALE);
    EXPECT_EQ(center.getBundle(BundleId::COMBAT).progress, 1);
}

TEST(CommunityCenterBundleTest, OrcSetRequiresFourFromSameHorde) {
    CommunityCenter center;

    for (uint8_t i = 0; i < ORC_HORDE_KILLS_REQUIRED - 1; ++i) {
        center.registerOrcKill(ORC_HORDE_A);
    }
    EXPECT_EQ(center.getBundle(BundleId::COMBAT).progress, 0);
    center.registerOrcKill(ORC_HORDE_B);
    EXPECT_EQ(center.getBundle(BundleId::COMBAT).progress, 0);
    center.registerOrcKill(ORC_HORDE_A);
    EXPECT_EQ(center.getBundle(BundleId::COMBAT).progress, 1);
}

TEST(CommunityCenterBundleTest, SkullSurvivalRequiresLeavingWithoutDamage) {
    CommunityCenter center;

    center.enterDungeonLevel(PLAYER_ALICE_ID, LEVEL_ONE, true);
    center.registerPlayerDamage(PLAYER_ALICE_ID);
    center.leaveDungeonLevel(PLAYER_ALICE_ID);
    EXPECT_EQ(center.getBundle(BundleId::COMBAT).progress, 0);

    center.enterDungeonLevel(PLAYER_BOB_ID, LEVEL_TWO, true);
    center.leaveDungeonLevel(PLAYER_BOB_ID);
    EXPECT_EQ(center.getBundle(BundleId::COMBAT).progress, 1);
}

TEST(CommunityCenterGameWorldTest, DonationRequiresProximity) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(PLAYER_ALICE_ID, "Alice"));
    Player* player = world.getPlayer(PLAYER_ALICE_ID);
    ASSERT_NE(player, nullptr);
    ASSERT_TRUE(addItem(*player, ItemId::STRAWBERRY, QualityLevel::INCREDIBLE,
                        CROPS_PER_ITEM_REQUIRED));
    const auto slot = findSlot(*player, ItemId::STRAWBERRY, QualityLevel::INCREDIBLE);
    ASSERT_TRUE(slot.has_value());

    EXPECT_FALSE(world.donateBundleItem(PLAYER_ALICE_ID, BundleId::CROPS, *slot,
                                        CROPS_PER_ITEM_REQUIRED));
    moveToCommunityCenter(world, PLAYER_ALICE_ID);
    EXPECT_TRUE(world.donateBundleItem(PLAYER_ALICE_ID, BundleId::CROPS, *slot,
                                       CROPS_PER_ITEM_REQUIRED));
    EXPECT_EQ(player->countItem(static_cast<uint16_t>(ItemId::STRAWBERRY)), 0);
}

TEST(CommunityCenterGameWorldTest, CropRewardGivesSeedsToAllPlayers) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(PLAYER_ALICE_ID, "Alice"));
    ASSERT_TRUE(world.addPlayer(PLAYER_BOB_ID, "Bob"));
    moveToCommunityCenter(world, PLAYER_ALICE_ID);
    moveToCommunityCenter(world, PLAYER_BOB_ID);

    Player* alice = world.getPlayer(PLAYER_ALICE_ID);
    Player* bob = world.getPlayer(PLAYER_BOB_ID);
    ASSERT_NE(alice, nullptr);
    ASSERT_NE(bob, nullptr);
    ASSERT_TRUE(
            addItem(*alice, ItemId::STRAWBERRY, QualityLevel::INCREDIBLE, CROPS_PER_ITEM_REQUIRED));
    ASSERT_TRUE(addItem(*alice, ItemId::GREEN_ONION, QualityLevel::INCREDIBLE,
                        CROPS_PER_ITEM_REQUIRED));
    ASSERT_TRUE(addItem(*alice, ItemId::POTATO, QualityLevel::INCREDIBLE, CROPS_PER_ITEM_REQUIRED));
    ASSERT_TRUE(
            addItem(*alice, ItemId::PUMPKIN, QualityLevel::INCREDIBLE, CROPS_PER_ITEM_REQUIRED));

    ASSERT_TRUE(donate(world, PLAYER_ALICE_ID, BundleId::CROPS, ItemId::STRAWBERRY,
                       QualityLevel::INCREDIBLE, CROPS_PER_ITEM_REQUIRED));
    ASSERT_TRUE(donate(world, PLAYER_ALICE_ID, BundleId::CROPS, ItemId::GREEN_ONION,
                       QualityLevel::INCREDIBLE, CROPS_PER_ITEM_REQUIRED));
    ASSERT_TRUE(donate(world, PLAYER_ALICE_ID, BundleId::CROPS, ItemId::POTATO,
                       QualityLevel::INCREDIBLE, CROPS_PER_ITEM_REQUIRED));
    ASSERT_TRUE(donate(world, PLAYER_ALICE_ID, BundleId::CROPS, ItemId::PUMPKIN,
                       QualityLevel::INCREDIBLE, CROPS_PER_ITEM_REQUIRED));

    EXPECT_TRUE(world.getCommunityCenter().isCompleted(BundleId::CROPS));
    for (const Player* player: {alice, bob}) {
        EXPECT_EQ(player->countItem(static_cast<uint16_t>(ItemId::STRAWBERRY_SEED)),
                  CROP_SEED_REWARD_QUANTITY);
        EXPECT_EQ(player->countItem(static_cast<uint16_t>(ItemId::GREEN_ONION_SEED)),
                  CROP_SEED_REWARD_QUANTITY);
        EXPECT_EQ(player->countItem(static_cast<uint16_t>(ItemId::POTATO_SEED)),
                  CROP_SEED_REWARD_QUANTITY);
        EXPECT_EQ(player->countItem(static_cast<uint16_t>(ItemId::PUMPKIN_SEED)),
                  CROP_SEED_REWARD_QUANTITY);
    }
}

TEST(CommunityCenterGameWorldTest, MetalRewardIsSharedBetweenPlayers) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(PLAYER_ALICE_ID, "Alice"));
    ASSERT_TRUE(world.addPlayer(PLAYER_BOB_ID, "Bob"));
    moveToCommunityCenter(world, PLAYER_ALICE_ID);
    moveToCommunityCenter(world, PLAYER_BOB_ID);

    Player* alice = world.getPlayer(PLAYER_ALICE_ID);
    Player* bob = world.getPlayer(PLAYER_BOB_ID);
    ASSERT_NE(alice, nullptr);
    ASSERT_NE(bob, nullptr);
    ASSERT_TRUE(addItem(*alice, ItemId::COAL, QualityLevel::BASE, COAL_REQUIRED / 2));
    ASSERT_TRUE(addItem(*bob, ItemId::COAL, QualityLevel::BASE, COAL_REQUIRED / 2));
    ASSERT_TRUE(addItem(*bob, ItemId::LAPIS, QualityLevel::BASE, LAPIS_REQUIRED));
    ASSERT_TRUE(addItem(*bob, ItemId::SILVER, QualityLevel::BASE, SILVER_REQUIRED));
    ASSERT_TRUE(addItem(*bob, ItemId::GOLD, QualityLevel::BASE, GOLD_REQUIRED));
    const uint32_t aliceGold = alice->getGoldenCoins();
    const uint32_t bobGold = bob->getGoldenCoins();

    ASSERT_TRUE(donate(world, PLAYER_ALICE_ID, BundleId::METALS, ItemId::COAL, QualityLevel::BASE,
                       COAL_REQUIRED / 2));
    ASSERT_TRUE(donate(world, PLAYER_BOB_ID, BundleId::METALS, ItemId::COAL, QualityLevel::BASE,
                       COAL_REQUIRED / 2));
    ASSERT_TRUE(donate(world, PLAYER_BOB_ID, BundleId::METALS, ItemId::LAPIS, QualityLevel::BASE,
                       LAPIS_REQUIRED));
    ASSERT_TRUE(donate(world, PLAYER_BOB_ID, BundleId::METALS, ItemId::SILVER, QualityLevel::BASE,
                       SILVER_REQUIRED));
    ASSERT_TRUE(donate(world, PLAYER_BOB_ID, BundleId::METALS, ItemId::GOLD, QualityLevel::BASE,
                       GOLD_REQUIRED));

    EXPECT_TRUE(world.getCommunityCenter().isCompleted(BundleId::METALS));
    EXPECT_EQ(alice->getGoldenCoins(), aliceGold + METALS_REWARD_GOLD);
    EXPECT_EQ(bob->getGoldenCoins(), bobGold + METALS_REWARD_GOLD);
}

TEST(CommunityCenterGameWorldTest, AnimalRewardAddsCowAndTwoChickens) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(PLAYER_ALICE_ID, "Alice"));
    moveToCommunityCenter(world, PLAYER_ALICE_ID);
    Player* player = world.getPlayer(PLAYER_ALICE_ID);
    ASSERT_NE(player, nullptr);
    ASSERT_TRUE(addItem(*player, ItemId::MILK, QualityLevel::BASE, MILK_REQUIRED));
    ASSERT_TRUE(addItem(*player, ItemId::EGG, QualityLevel::BASE, EGGS_REQUIRED));

    ASSERT_TRUE(donate(world, PLAYER_ALICE_ID, BundleId::ANIMAL_PRODUCTS, ItemId::MILK,
                       QualityLevel::BASE, MILK_REQUIRED));
    ASSERT_TRUE(donate(world, PLAYER_ALICE_ID, BundleId::ANIMAL_PRODUCTS, ItemId::EGG,
                       QualityLevel::BASE, EGGS_REQUIRED));

    const auto& animals = world.getFarm().getAnimals();
    EXPECT_EQ(std::count_if(
                      animals.begin(), animals.end(),
                      [](const FarmAnimal& animal) { return animal.getType() == AnimalType::COW; }),
              COW_REWARD_COUNT);
    EXPECT_EQ(std::count_if(animals.begin(), animals.end(),
                            [](const FarmAnimal& animal) {
                                return animal.getType() == AnimalType::CHICKEN;
                            }),
              CHICKEN_REWARD_COUNT);
}

TEST(CommunityCenterGameWorldTest, AnimalRewardPaysGoldWhenFarmIsFull) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(PLAYER_ALICE_ID, "Alice"));
    moveToCommunityCenter(world, PLAYER_ALICE_ID);
    Player* player = world.getPlayer(PLAYER_ALICE_ID);
    ASSERT_NE(player, nullptr);
    ASSERT_TRUE(addItem(*player, ItemId::MILK, QualityLevel::BASE, MILK_REQUIRED));
    ASSERT_TRUE(addItem(*player, ItemId::EGG, QualityLevel::BASE, EGGS_REQUIRED));
    const uint32_t goldBefore = player->getGoldenCoins();

    for (uint8_t i = 0; i < COW_FARM_CAP; ++i) {
        ASSERT_TRUE(world.getFarm().addAnimal(
                AnimalType::COW, {FARM_ANIMAL_X_SPACING * static_cast<float>(i), FARM_ANIMAL_Y}));
    }
    for (uint8_t i = 0; i < CHICKEN_FARM_CAP; ++i) {
        ASSERT_TRUE(world.getFarm().addAnimal(
                AnimalType::CHICKEN,
                {FARM_ANIMAL_X_SPACING * static_cast<float>(i), FARM_CHICKEN_Y}));
    }

    ASSERT_TRUE(donate(world, PLAYER_ALICE_ID, BundleId::ANIMAL_PRODUCTS, ItemId::MILK,
                       QualityLevel::BASE, MILK_REQUIRED));
    ASSERT_TRUE(donate(world, PLAYER_ALICE_ID, BundleId::ANIMAL_PRODUCTS, ItemId::EGG,
                       QualityLevel::BASE, EGGS_REQUIRED));

    EXPECT_EQ(player->getGoldenCoins(), goldBefore + FULL_FARM_ANIMAL_COMPENSATION);
}

TEST(CommunityCenterGameWorldTest, MoneyRewardActivatesNextDayMarketDiscount) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(PLAYER_ALICE_ID, "Alice"));
    moveToCommunityCenter(world, PLAYER_ALICE_ID);
    Player* player = world.getPlayer(PLAYER_ALICE_ID);
    ASSERT_NE(player, nullptr);
    const uint32_t goldBefore = player->getGoldenCoins();
    player->addGoldenCoins(MONEY_REQUIRED);

    EXPECT_TRUE(world.donateMoney(PLAYER_ALICE_ID, MONEY_REQUIRED));
    EXPECT_EQ(player->getGoldenCoins(), goldBefore);
    EXPECT_TRUE(world.getCommunityCenter().isCompleted(BundleId::MONEY));

    player->setReadyForNextDay(true);
    world.updateTick(TICK_SECONDS);
    world.updateTick(TICK_SECONDS);
    EXPECT_EQ(world.getCurrentDay(), SECOND_DAY);
    EXPECT_TRUE(world.isMarketRewardActive());

    player->setReadyForNextDay(true);
    world.updateTick(TICK_SECONDS);
    world.updateTick(TICK_SECONDS);
    EXPECT_EQ(world.getCurrentDay(), THIRD_DAY);
    EXPECT_FALSE(world.isMarketRewardActive());
}

TEST(CommunityCenterGameWorldTest, AcceptEndDayMarksPlayerReady) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(PLAYER_ALICE_ID, "Alice"));
    Player* player = world.getPlayer(PLAYER_ALICE_ID);
    ASSERT_NE(player, nullptr);
    EXPECT_FALSE(player->isReadyForNextDay());

    EXPECT_TRUE(world.acceptEndDay(PLAYER_ALICE_ID));
    EXPECT_TRUE(player->isReadyForNextDay());
}

TEST(CommunityCenterGameWorldTest, MarketModifiersApplyToBuyAndSellPrices) {
    const GameConfig config = makeTestConfig();
    TradePriceResolver resolver(config);

    EXPECT_EQ(resolver.getBuyPrice(ItemId::STRAWBERRY_SEED).value_or(0), STRAWBERRY_SEED_BUY_PRICE);
    EXPECT_EQ(resolver.getSellPrice(ItemId::STRAWBERRY, QualityLevel::BASE).value_or(0),
              STRAWBERRY_BASE_SELL_PRICE);

    resolver.setModifiers(MARKET_REWARD_BUY_MULTIPLIER, MARKET_REWARD_SELL_MULTIPLIER);
    EXPECT_EQ(resolver.getBuyPrice(ItemId::STRAWBERRY_SEED).value_or(0),
              STRAWBERRY_SEED_DISCOUNTED_BUY_PRICE);
    EXPECT_EQ(resolver.getSellPrice(ItemId::STRAWBERRY, QualityLevel::BASE).value_or(0),
              STRAWBERRY_DOUBLED_SELL_PRICE);
}

TEST(CommunityCenterGameWorldTest, CombatRewardBuffsEveryPlayer) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(PLAYER_ALICE_ID, "Alice"));
    ASSERT_TRUE(world.addPlayer(PLAYER_BOB_ID, "Bob"));
    Player* alice = world.getPlayer(PLAYER_ALICE_ID);
    Player* bob = world.getPlayer(PLAYER_BOB_ID);
    ASSERT_NE(alice, nullptr);
    ASSERT_NE(bob, nullptr);
    const float aliceMaxHealth = alice->getMaxHealth();
    const float aliceMaxEnergy = alice->getMaxEnergy();
    const float bobMaxHealth = bob->getMaxHealth();
    const float bobMaxEnergy = bob->getMaxEnergy();

    CommunityCenter& center = world.getCommunityCenter();
    center.registerSkeletonKill(LEVEL_ONE);
    center.registerSkeletonKill(LEVEL_TWO);
    center.registerSkeletonKill(LEVEL_THREE);
    center.registerVampireKill(LEVEL_ONE, VAMPIRE_A_ID, VAMPIRE_B_ID, EnemyType::VAMPIRE_MALE);
    center.registerVampireKill(LEVEL_ONE, VAMPIRE_B_ID, VAMPIRE_A_ID, EnemyType::VAMPIRE_FEMALE);
    for (uint8_t i = 0; i < ORC_HORDE_KILLS_REQUIRED; ++i) {
        center.registerOrcKill(ORC_HORDE_D);
    }

    auto& enemies = world.getDungeon().getLevel(LEVEL_ONE).getEnemies();
    enemies.clear();
    enemies.push_back(std::make_unique<Skull>(SKULL_ENEMY_ID, EnemyType::SKULL_BLUE_FLAME,
                                              Position{DUNGEON_START_X, DUNGEON_START_Y},
                                              config.enemies.at(EnemyType::SKULL_BLUE_FLAME)));
    ASSERT_TRUE(world.changePlayerZone(
            1, {{DUNGEON_START_X, DUNGEON_START_Y}, MapZone::DUNGEON, LEVEL_ONE}));
    ASSERT_TRUE(world.changePlayerZone(PLAYER_ALICE_ID,
                                       {{BED_X, BED_Y}, MapZone::FARM, FARM_DUNGEON_LEVEL}));

    EXPECT_TRUE(center.isCompleted(BundleId::COMBAT));
    EXPECT_FLOAT_EQ(alice->getMaxHealth(), aliceMaxHealth * COMBAT_REWARD_MULTIPLIER);
    EXPECT_FLOAT_EQ(alice->getMaxEnergy(), aliceMaxEnergy * COMBAT_REWARD_MULTIPLIER);
    EXPECT_FLOAT_EQ(bob->getMaxHealth(), bobMaxHealth * COMBAT_REWARD_MULTIPLIER);
    EXPECT_FLOAT_EQ(bob->getMaxEnergy(), bobMaxEnergy * COMBAT_REWARD_MULTIPLIER);
}

TEST(CommunityCenterGameWorldTest, CompletingAllBundlesFinishesTheGame) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(PLAYER_ALICE_ID, "Alice"));
    moveToCommunityCenter(world, PLAYER_ALICE_ID);
    Player* player = world.getPlayer(PLAYER_ALICE_ID);
    ASSERT_NE(player, nullptr);
    player->addGoldenCoins(MONEY_REQUIRED);

    CommunityCenter& center = world.getCommunityCenter();
    completeItemBundle(center, BundleId::CROPS);
    completeItemBundle(center, BundleId::METALS);
    completeItemBundle(center, BundleId::ANIMAL_PRODUCTS);
    completeCombatBundle(center);
    ASSERT_FALSE(center.allCompleted());

    EXPECT_TRUE(world.donateMoney(PLAYER_ALICE_ID, MONEY_REQUIRED));
    EXPECT_TRUE(center.allCompleted());
    EXPECT_EQ(world.getState(), GameState::FINISHED);
    EXPECT_TRUE(world.makeSnapshot().isGameWon);
}
