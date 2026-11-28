#include <cstdint>
#include <optional>

#include "client/game/InteractionResolver.h"
#include "client/game/PlayerRules.h"
#include "client/game/SavedAppearance.h"
#include "common/constants/model/Direction.h"
#include "common/constants/model/EntityType.h"
#include "common/constants/model/PlayerState.h"
#include "common/constants/model/PointOfInterest.h"
#include "common/messages/ChatInput.h"
#include "common/snapshots/PlayerDTO.h"
#include "gtest/gtest.h"

namespace {

InteractionScene baseScene() {
    InteractionScene scene;
    scene.x = 7;
    scene.y = 9;
    scene.direction = static_cast<uint8_t>(Direction::RIGHT);
    return scene;
}

TEST(ChatInputTest, ParsesCommandWithoutChangingIt) {
    const ChatInput input = ChatInput::parse("/attack");
    EXPECT_EQ(input.kind, ChatInput::Kind::Command);
    EXPECT_EQ(input.text, "/attack");
    EXPECT_TRUE(input.recipient.empty());
}

TEST(ChatInputTest, ParsesBroadcast) {
    const ChatInput input = ChatInput::parse("hola a todos");
    EXPECT_EQ(input.kind, ChatInput::Kind::Broadcast);
    EXPECT_EQ(input.text, "hola a todos");
}

TEST(ChatInputTest, ParsesPrivateKeepingTheExactBody) {
    const ChatInput input = ChatInput::parse("@Ana hola  ");
    EXPECT_EQ(input.kind, ChatInput::Kind::Private);
    EXPECT_EQ(input.recipient, "Ana");
    EXPECT_EQ(input.text, "hola  ");
}

TEST(ChatInputTest, PrivateWithoutSpaceIsIgnored) {
    EXPECT_EQ(ChatInput::parse("@Ana").kind, ChatInput::Kind::Invalid);
}

TEST(ChatInputTest, EmptyTextIsBroadcast) {
    const ChatInput input = ChatInput::parse("");
    EXPECT_EQ(input.kind, ChatInput::Kind::Broadcast);
    EXPECT_TRUE(input.text.empty());
}

TEST(PlayerRulesTest, ZeroVitalsMeanUnconsciousEvenWhenStateIsTransient) {
    PlayerDTO player;
    player.state = static_cast<uint8_t>(PlayerState::MINING);
    player.hp = 10;
    player.energy = 0;
    EXPECT_TRUE(PlayerRules::isUnconscious(player));
}

TEST(PlayerRulesTest, ExplicitUnconsciousStateWins) {
    PlayerDTO player;
    player.state = static_cast<uint8_t>(PlayerState::UNCONSCIOUS);
    player.hp = 50;
    player.energy = 50;
    EXPECT_TRUE(PlayerRules::isUnconscious(player));
}

TEST(PlayerRulesTest, AwakePlayerWithVitalsIsConscious) {
    PlayerDTO player;
    player.state = static_cast<uint8_t>(PlayerState::ATTACKING);
    player.hp = 50;
    player.energy = 50;
    EXPECT_FALSE(PlayerRules::isUnconscious(player));
}

TEST(InteractionResolverTest, GroundItemHasPriorityOverEverything) {
    InteractionScene scene = baseScene();
    scene.groundItem = true;
    scene.otherPlayer = true;
    scene.hasSelectedItem = true;
    scene.animal = true;
    scene.entityType = static_cast<uint8_t>(EntityType::CROP);
    scene.bed = true;
    scene.poi = static_cast<uint8_t>(PointOfInterest::MARKET_ROBIN);

    const Interaction action = InteractionResolver::resolve(scene);
    EXPECT_EQ(action.kind, Interaction::Kind::Collect);
    EXPECT_EQ(action.direction, scene.direction);
}

TEST(InteractionResolverTest, ClickingAnotherPlayerConsumesTheCell) {
    InteractionScene scene = baseScene();
    scene.otherPlayer = true;
    scene.bed = true;
    EXPECT_EQ(InteractionResolver::resolve(scene).kind, Interaction::Kind::None);

    scene.hasSelectedItem = true;
    EXPECT_EQ(InteractionResolver::resolve(scene).kind, Interaction::Kind::Gift);
}

TEST(InteractionResolverTest, AnimalUsesTheDirectionToItsSprite) {
    InteractionScene scene = baseScene();
    scene.animal = true;
    scene.animalDirection = static_cast<uint8_t>(Direction::DOWN);

    const Interaction action = InteractionResolver::resolve(scene);
    EXPECT_EQ(action.kind, Interaction::Kind::Collect);
    EXPECT_EQ(action.direction, scene.animalDirection);
}

TEST(InteractionResolverTest, CropIsHarvestedAndChestOpened) {
    InteractionScene scene = baseScene();
    scene.entityType = static_cast<uint8_t>(EntityType::CROP);
    EXPECT_EQ(InteractionResolver::resolve(scene).kind, Interaction::Kind::Harvest);

    scene.entityType = static_cast<uint8_t>(EntityType::CHEST);
    scene.entityId = 42;
    const Interaction chest = InteractionResolver::resolve(scene);
    EXPECT_EQ(chest.kind, Interaction::Kind::OpenChest);
    EXPECT_EQ(chest.entityId, 42U);
}

TEST(InteractionResolverTest, DungeonChestOnlyWhenClosedAndTrapIsIgnored) {
    InteractionScene scene = baseScene();
    scene.entityType = static_cast<uint8_t>(EntityType::DUNGEON_CHEST);
    scene.entityId = 11;
    EXPECT_EQ(InteractionResolver::resolve(scene).kind, Interaction::Kind::None);

    scene.entityClosed = true;
    const Interaction treasure = InteractionResolver::resolve(scene);
    EXPECT_EQ(treasure.kind, Interaction::Kind::Treasure);
    EXPECT_EQ(treasure.entityId, 11U);

    scene.entityType = static_cast<uint8_t>(EntityType::DUNGEON_TRAP);
    EXPECT_EQ(InteractionResolver::resolve(scene).kind, Interaction::Kind::None);
}

TEST(InteractionResolverTest, BlockingEntitiesDoNotFallThroughToTheBed) {
    InteractionScene scene = baseScene();
    scene.entityType = static_cast<uint8_t>(EntityType::ROCK);
    scene.bed = true;
    EXPECT_EQ(InteractionResolver::resolve(scene).kind, Interaction::Kind::None);
}

TEST(InteractionResolverTest, ProjectileFallsThroughToTheBed) {
    InteractionScene scene = baseScene();
    scene.entityType = static_cast<uint8_t>(EntityType::PROJECTILE);
    scene.bed = true;
    EXPECT_EQ(InteractionResolver::resolve(scene).kind, Interaction::Kind::Sleep);
}

TEST(InteractionResolverTest, NpcOpensTheRightShop) {
    InteractionScene scene = baseScene();
    scene.poi = static_cast<uint8_t>(PointOfInterest::MARKET_ROBIN);
    EXPECT_EQ(InteractionResolver::resolve(scene).kind, Interaction::Kind::OpenMerchantShop);

    scene.poi = static_cast<uint8_t>(PointOfInterest::MARKET_PIERRE);
    const Interaction merchant = InteractionResolver::resolve(scene);
    EXPECT_EQ(merchant.kind, Interaction::Kind::OpenMerchantShop);
    EXPECT_EQ(merchant.poi, scene.poi);
}

TEST(InteractionResolverTest, SeedsPlantAndDecorationsArePlaced) {
    InteractionScene scene = baseScene();
    scene.hasSelectedItem = true;
    scene.selectedSlot = 3;
    scene.crop = 2;

    const Interaction planted = InteractionResolver::resolve(scene);
    EXPECT_EQ(planted.kind, Interaction::Kind::Plant);
    EXPECT_EQ(planted.crop, 2U);
    EXPECT_EQ(planted.direction, scene.direction);

    scene.crop.reset();
    scene.decoration = true;
    const Interaction placed = InteractionResolver::resolve(scene);
    EXPECT_EQ(placed.kind, Interaction::Kind::PlaceDecoration);
    EXPECT_EQ(placed.slot, 3U);
    EXPECT_EQ(placed.x, scene.x);
    EXPECT_EQ(placed.y, scene.y);
}

TEST(InteractionResolverTest, EmptyHandDoesNothing) {
    InteractionScene scene = baseScene();
    EXPECT_EQ(InteractionResolver::resolve(scene).kind, Interaction::Kind::None);
}

TEST(SavedAppearanceTest, BlankAppearanceIsDetected) {
    EXPECT_TRUE(SavedAppearance::isBlank(CharacterAppearance{}));
    CharacterAppearance dressed;
    dressed.shirtIndex = 85;
    dressed.pantsIndex = 15;
    EXPECT_FALSE(SavedAppearance::isBlank(dressed));
}

TEST(SavedAppearanceTest, MissingAppearanceNeverOverridesServer) {
    CharacterAppearance server;
    server.shirtIndex = 1;
    EXPECT_FALSE(SavedAppearance::shouldOverride(server, std::nullopt));
}

TEST(SavedAppearanceTest, StoredZerosDoNotEraseServerAppearance) {
    CharacterAppearance server;
    server.shirtIndex = 1;
    server.hairIndex = 3;
    EXPECT_FALSE(SavedAppearance::shouldOverride(server, CharacterAppearance{}));
}

TEST(SavedAppearanceTest, RealStoredAppearanceOverridesServer) {
    CharacterAppearance server;
    server.shirtIndex = 1;
    CharacterAppearance saved;
    saved.shirtIndex = 85;
    saved.pantsIndex = 15;
    EXPECT_TRUE(SavedAppearance::shouldOverride(server, saved));
}

TEST(SavedAppearanceTest, BlankServerAppearanceCanBeReplaced) {
    EXPECT_TRUE(SavedAppearance::shouldOverride(CharacterAppearance{}, CharacterAppearance{}));
}

}  // namespace
