#include "server/model/entities/vampire.h"

#include <memory>

#include "common/constants/model/MapZone.h"
#include "gtest/gtest.h"
#include "server/model/dungeon/dungeonLevel.h"
#include "server/model/gameWorld.h"

namespace {

constexpr uint8_t TEST_LEVEL = 1;
constexpr float VAMPIRE_HEALTH = 100.0F;
constexpr float VAMPIRE_ATTACK = 10.0F;
constexpr float VAMPIRE_SPEED = 20.0F;

std::unique_ptr<Vampire> makeVampire(uint16_t id, EnemyType type, uint16_t partnerId,
                                     Position position = {10.0F, 10.0F},
                                     float attack = VAMPIRE_ATTACK) {
    return std::make_unique<Vampire>(
            id, type, position, partnerId,
            EnemyStatsConfig{VAMPIRE_HEALTH, attack, VAMPIRE_SPEED, 0, 0, 0.0F, TEST_LEVEL});
}

DungeonLevel makeLevel(const GameConfig& config) {
    return DungeonLevel(TEST_LEVEL, config, std::make_shared<HordeIdGenerator>());
}

}  // namespace

TEST(VampireFrenzyTest, KillingTheFemaleDoublesTheMaleAttackDamage) {
    const GameConfig config;
    DungeonLevel level = makeLevel(config);
    auto male = makeVampire(1, EnemyType::VAMPIRE_MALE, 2);
    auto female = makeVampire(2, EnemyType::VAMPIRE_FEMALE, 1);
    Vampire* malePtr = male.get();
    Vampire* femalePtr = female.get();
    level.getEnemies().push_back(std::move(male));
    level.getEnemies().push_back(std::move(female));

    femalePtr->takeDamage(1000.0F);
    level.updateTick(0.016F);

    EXPECT_TRUE(femalePtr->getIsDead());
    EXPECT_TRUE(malePtr->getIsInFrenzy());
    EXPECT_FLOAT_EQ(malePtr->getAttackDamage(), VAMPIRE_ATTACK * 2.0F);
}

TEST(VampireFrenzyTest, KillingTheMaleDoublesTheFemaleMovementSpeed) {
    const GameConfig config;
    DungeonLevel level = makeLevel(config);
    auto male = makeVampire(1, EnemyType::VAMPIRE_MALE, 2);
    auto female = makeVampire(2, EnemyType::VAMPIRE_FEMALE, 1);
    Vampire* malePtr = male.get();
    Vampire* femalePtr = female.get();
    level.getEnemies().push_back(std::move(male));
    level.getEnemies().push_back(std::move(female));

    malePtr->takeDamage(1000.0F);
    level.updateTick(0.016F);

    EXPECT_TRUE(femalePtr->getIsInFrenzy());
    EXPECT_FLOAT_EQ(femalePtr->getMovementSpeed(), VAMPIRE_SPEED * 2.0F);
}

TEST(VampireFrenzyTest, FrenzyIsAppliedOnlyOnceAndNeverToTheDeadPartner) {
    const GameConfig config;
    DungeonLevel level = makeLevel(config);
    auto male = makeVampire(1, EnemyType::VAMPIRE_MALE, 2);
    auto female = makeVampire(2, EnemyType::VAMPIRE_FEMALE, 1);
    Vampire* malePtr = male.get();
    Vampire* femalePtr = female.get();
    level.getEnemies().push_back(std::move(male));
    level.getEnemies().push_back(std::move(female));

    femalePtr->takeDamage(1000.0F);
    for (int i = 0; i < 10; ++i) {
        level.updateTick(0.016F);
    }

    EXPECT_FLOAT_EQ(malePtr->getAttackDamage(), VAMPIRE_ATTACK * 2.0F);
    EXPECT_FALSE(femalePtr->getIsInFrenzy());
    EXPECT_FLOAT_EQ(femalePtr->getAttackDamage(), VAMPIRE_ATTACK);
}

TEST(VampireBloodReviveTest, BloodRevivesAfterTheDelayAndRestoresBaseStats) {
    auto vampire = makeVampire(1, EnemyType::VAMPIRE_MALE, 2);
    vampire->takeDamage(1000.0F);
    vampire->notifyBloodNearby();

    vampire->updateTick(2.9F);
    EXPECT_TRUE(vampire->getIsDead());

    vampire->updateTick(0.2F);
    EXPECT_FALSE(vampire->getIsDead());
    EXPECT_FLOAT_EQ(vampire->getCurrentHealth(), VAMPIRE_HEALTH);
    EXPECT_FALSE(vampire->getIsInFrenzy());
    EXPECT_FLOAT_EQ(vampire->getAttackDamage(), VAMPIRE_ATTACK);
    EXPECT_FLOAT_EQ(vampire->getMovementSpeed(), VAMPIRE_SPEED);
}

TEST(VampireBloodReviveTest, DeadVampireStaysDeadWithoutBlood) {
    auto vampire = makeVampire(1, EnemyType::VAMPIRE_FEMALE, 2);
    vampire->takeDamage(1000.0F);

    for (int i = 0; i < 10; ++i) {
        vampire->updateTick(1.0F);
    }

    EXPECT_TRUE(vampire->getIsDead());
}

TEST(VampireBloodReviveTest, BloodOnlyAffectsDeadVampiresInsideTheRadius) {
    const GameConfig config;
    DungeonLevel level = makeLevel(config);
    auto near = makeVampire(1, EnemyType::VAMPIRE_MALE, 2, {10.0F, 10.0F});
    auto far = makeVampire(3, EnemyType::VAMPIRE_MALE, 4, {200.0F, 200.0F});
    Vampire* nearPtr = near.get();
    Vampire* farPtr = far.get();
    level.getEnemies().push_back(std::move(near));
    level.getEnemies().push_back(std::move(far));
    nearPtr->takeDamage(1000.0F);
    farPtr->takeDamage(1000.0F);

    level.notifyBloodAt({10.0F, 10.0F}, 5.0F);
    for (int i = 0; i < 210; ++i) {
        level.updateTick(0.016F);
    }

    EXPECT_FALSE(nearPtr->getIsDead());
    EXPECT_TRUE(farPtr->getIsDead());
}

TEST(VampireCombatTest, GravelyInjuredPlayerCausesNearbyDeadVampireToRevive) {
    const GameConfig config;
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "player"));
    Player* player = world.getPlayer(1);
    player->setMapPosition({{10.0F, 10.0F}, MapZone::DUNGEON, TEST_LEVEL});
    player->setHealth(player->getMaxHealth() * 0.18F);

    auto& enemies = world.getDungeon().getLevel(TEST_LEVEL).getEnemies();
    enemies.push_back(makeVampire(1, EnemyType::VAMPIRE_MALE, 2));
    Vampire* deadVampire = static_cast<Vampire*>(enemies.back().get());
    deadVampire->takeDamage(1000.0F);
    enemies.push_back(makeVampire(2, EnemyType::VAMPIRE_FEMALE, 1, {10.0F, 10.0F}, 1.0F));

    for (int i = 0; i < 210; ++i) {
        world.updateTick(0.016F);
    }

    EXPECT_FALSE(deadVampire->getIsDead());
}
