#include <cstdint>

#include "common/constants/model/AnimalType.h"
#include "common/constants/model/CropSpecies.h"
#include "common/constants/model/ItemType.h"
#include "common/constants/model/MineralType.h"
#include "common/constants/model/Position.h"
#include "common/constants/model/QualityLevel.h"
#include "gtest/gtest.h"
#include "server/model/farming/farm.h"
#include "server/model/farming/farmTile.h"
#include "server/model/items/itemFactory.h"
#include "server/model/mining/rockTypes.h"

namespace {

MiningResult successfulMining(MineralType mineral) {
    MiningResult result;
    result.success = true;
    result.destroyed = false;
    result.mineral = mineral;
    return result;
}

AnimalProduct animalProduct(AnimalType producer, uint32_t quantity) {
    return AnimalProduct{producer, Position{0.0f, 0.0f}, quantity};
}

}  // namespace

TEST(ItemFactoryTest, MiningProducesCatalogItemForEachMineral) {
    struct Case {
        MineralType mineral;
        uint16_t expectedId;
        const char* expectedName;
    };

    const Case cases[] = {
            {MineralType::COAL, 101, "Carbón"},
            {MineralType::LAPIS, 102, "Lapislázuli"},
            {MineralType::SILVER, 103, "Plata"},
            {MineralType::GOLD, 104, "Oro"},
    };

    for (const auto& testCase: cases) {
        const auto stack = ItemFactory::createFromMining(successfulMining(testCase.mineral));
        ASSERT_TRUE(stack.has_value()) << "mineral id " << testCase.expectedId;
        EXPECT_EQ(stack->item.id, testCase.expectedId);
        EXPECT_EQ(stack->item.name, testCase.expectedName);
        EXPECT_EQ(stack->item.type, ItemType::MINERAL);
        EXPECT_EQ(stack->item.quality, QualityLevel::BASE);
        EXPECT_FALSE(stack->item.isTool);
        EXPECT_EQ(stack->quantity, 1);
    }
}

TEST(ItemFactoryTest, MiningKeepsRequestedQuantity) {
    constexpr uint8_t QUANTITY = 5;

    const auto stack = ItemFactory::createFromMining(successfulMining(MineralType::COAL), QUANTITY);

    ASSERT_TRUE(stack.has_value());
    EXPECT_EQ(stack->item.id, 101);
    EXPECT_EQ(stack->quantity, QUANTITY);
}

TEST(ItemFactoryTest, MiningReturnsNothingWhenMineralIsDestroyed) {
    MiningResult result = successfulMining(MineralType::LAPIS);
    result.destroyed = true;

    EXPECT_FALSE(ItemFactory::createFromMining(result).has_value());
}

TEST(ItemFactoryTest, MiningReturnsNothingWhenRockIsNotBrokenYet) {
    MiningResult result = successfulMining(MineralType::GOLD);
    result.success = false;

    EXPECT_FALSE(ItemFactory::createFromMining(result).has_value());
}

TEST(ItemFactoryTest, MiningReturnsNothingForZeroQuantity) {
    EXPECT_FALSE(ItemFactory::createFromMining(successfulMining(MineralType::COAL), 0).has_value());
}

TEST(ItemFactoryTest, HarvestProducesCropItemForEachSpecies) {
    struct Case {
        CropSpecies species;
        uint16_t expectedId;
    };

    const Case cases[] = {
            {CropSpecies::STRAWBERRY, 201},
            {CropSpecies::GREEN_ONION, 202},
            {CropSpecies::POTATO, 203},
            {CropSpecies::PUMPKIN, 204},
    };

    for (const auto& testCase: cases) {
        const HarvestResult result{testCase.species, QualityLevel::BASE};
        const auto stack = ItemFactory::createFromHarvest(result);
        ASSERT_TRUE(stack.has_value()) << "crop id " << testCase.expectedId;
        EXPECT_EQ(stack->item.id, testCase.expectedId);
        EXPECT_EQ(stack->item.type, ItemType::CROP);
    }
}

TEST(ItemFactoryTest, HarvestKeepsCalculatedQuality) {
    const HarvestResult result{CropSpecies::STRAWBERRY, QualityLevel::EXCELLENT};

    const auto stack = ItemFactory::createFromHarvest(result);

    ASSERT_TRUE(stack.has_value());
    EXPECT_EQ(stack->item.id, 201);
    EXPECT_EQ(stack->item.quality, QualityLevel::EXCELLENT);
}

TEST(ItemFactoryTest, HarvestReturnsNothingForZeroQuantity) {
    const HarvestResult result{CropSpecies::PUMPKIN, QualityLevel::BASE};

    EXPECT_FALSE(ItemFactory::createFromHarvest(result, 0).has_value());
}

TEST(ItemFactoryTest, AnimalProductMapsCowToMilkAndChickenToEgg) {
    const auto milk = ItemFactory::createFromAnimal(animalProduct(AnimalType::COW, 1));
    const auto egg = ItemFactory::createFromAnimal(animalProduct(AnimalType::CHICKEN, 2));

    ASSERT_TRUE(milk.has_value());
    EXPECT_EQ(milk->item.id, 401);
    EXPECT_EQ(milk->item.name, "Leche");
    EXPECT_EQ(milk->item.type, ItemType::ANIMAL_PRODUCT);
    EXPECT_EQ(milk->quantity, 1);

    ASSERT_TRUE(egg.has_value());
    EXPECT_EQ(egg->item.id, 402);
    EXPECT_EQ(egg->item.name, "Huevo");
    EXPECT_EQ(egg->item.type, ItemType::ANIMAL_PRODUCT);
    EXPECT_EQ(egg->quantity, 2);
}

TEST(ItemFactoryTest, AnimalProductReturnsNothingWhenQuantityIsZero) {
    EXPECT_FALSE(ItemFactory::createFromAnimal(animalProduct(AnimalType::COW, 0)).has_value());
}

TEST(ItemFactoryTest, SeedMapsEachCropSpecies) {
    struct Case {
        CropSpecies species;
        uint16_t expectedId;
    };

    const Case cases[] = {
            {CropSpecies::STRAWBERRY, 301},
            {CropSpecies::GREEN_ONION, 302},
            {CropSpecies::POTATO, 303},
            {CropSpecies::PUMPKIN, 304},
    };

    for (const auto& testCase: cases) {
        const auto stack = ItemFactory::createSeed(testCase.species);
        ASSERT_TRUE(stack.has_value()) << "seed id " << testCase.expectedId;
        EXPECT_EQ(stack->item.id, testCase.expectedId);
        EXPECT_EQ(stack->item.type, ItemType::SEED);
    }
}

TEST(ItemFactoryTest, SeedKeepsRequestedQuantityAndReturnsNothingForZero) {
    const auto stack = ItemFactory::createSeed(CropSpecies::POTATO, 3);

    ASSERT_TRUE(stack.has_value());
    EXPECT_EQ(stack->quantity, 3);
    EXPECT_FALSE(ItemFactory::createSeed(CropSpecies::POTATO, 0).has_value());
}

TEST(ItemFactoryTest, UnknownCatalogIdReturnsNothing) {
    EXPECT_FALSE(ItemFactory::createFromCatalog(9999).has_value());
}
