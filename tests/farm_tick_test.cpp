#include <optional>

#include "common/config/game_config.h"
#include "gtest/gtest.h"
#include "server/model/farming/farm.h"

namespace {

GameConfig makeFarmConfig() {
    GameConfig config;
    config.game.day_duration.medium_seconds = 20.0f;  // 1 segundo = 1 hora de juego
    config.crops[CropSpecies::PUMPKIN] = CropConfig{1, 1, 1, std::nullopt};
    config.quality.max_luck_bonus = 0.0f;
    config.quality.water_penalty_per_hour = 0.0f;
    config.quality.harvest_penalty_per_hour = 10.0f;
    config.quality.perfect_min_score = 95.0f;
    config.quality.incredible_min_score = 80.0f;
    config.quality.excellent_min_score = 60.0f;
    config.quality.good_min_score = 40.0f;
    return config;
}

}  // namespace

TEST(FarmTickTest, MultipleHoursInOneTickRunEveryHourlyTick) {
    const GameConfig config = makeFarmConfig();
    Farm farm(config);
    ASSERT_TRUE(farm.till(0.0f, 0.0f));
    ASSERT_TRUE(farm.plant(0.0f, 0.0f, CropSpecies::PUMPKIN));
    ASSERT_TRUE(farm.water(0.0f, 0.0f));
    farm.advanceDay();
    ASSERT_EQ(farm.getTiles().begin()->second.getCrop()->getState(), CropState::READY_TO_HARVEST);

    farm.updateTick(3.0f);  // 3 horas de juego

    const auto harvest = farm.harvest(0.0f, 0.0f);
    ASSERT_TRUE(harvest.has_value());
    EXPECT_EQ(harvest->quality, QualityLevel::EXCELLENT);  // 100 - 3 * 10 = 70
}
