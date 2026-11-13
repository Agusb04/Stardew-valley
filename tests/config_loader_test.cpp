#include "common/config/config_loader.h"

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <system_error>

#include "gtest/gtest.h"

namespace {

class TemporaryToml {
public:
    TemporaryToml(const std::string& name, const std::string& contents):
            path(std::filesystem::temp_directory_path() / name) {
        std::ofstream file(path);
        if (!file.is_open()) {
            throw std::runtime_error("Could not create temporary TOML file");
        }
        file << contents;
    }

    ~TemporaryToml() {
        std::error_code error;
        std::filesystem::remove(path, error);
    }

    const std::filesystem::path& get_path() const { return path; }

private:
    std::filesystem::path path;
};

std::string valid_toml() {
    return R"toml(
[game]
day_speed = "medium"
max_players = 4

[game.day_duration]
slow = 1200
medium = 840
fast = 480

[player]
initial_health = 100.0
initial_energy = 100.0
weapon_damage = 10.0
movement_speed = 100.0
action_energy_cost = 2.0
initial_gold_min = 0
initial_gold_max = 100

[audio]
sound_volume = 80
music_volume = 60

[enemies.skeleton]
health = 40.0
damage = 10.0
speed = 30.0
gold_min = 5
gold_max = 25

[enemies.orc]
health = 70.0
damage = 20.0
speed = 35.0
gold_min = 5
gold_max = 25

[enemies.vampire_male]
health = 120.0
damage = 40.0
speed = 45.0
gold_min = 5
gold_max = 25

[enemies.vampire_female]
health = 100.0
damage = 25.0
speed = 70.0
gold_min = 5
gold_max = 25

[enemies.skull_blue_flame]
health = 1.0
damage = 15.0
speed = 25.0
gold_min = 5
gold_max = 25

[enemies.skull_green_flame]
health = 1.0
damage = 30.0
speed = 12.5
gold_min = 5
gold_max = 25

[animals.cow]
max_per_farm = 5
production_interval_days = 2
product_quantity = 1
drops_on_ground = false

[animals.chicken]
max_per_farm = 10
production_interval_days = 1
product_quantity = 1
drops_on_ground = true

[crops.strawberry]
required_water_per_day = 2
min_water_per_day = 2
growth_days = 4
regrowth_days = 2

[crops.green_onion]
required_water_per_day = 3
min_water_per_day = 3
growth_days = 2

[crops.potato]
required_water_per_day = 2
min_water_per_day = 1
growth_days = 3

[crops.pumpkin]
required_water_per_day = 1
min_water_per_day = 1
growth_days = 7

[quality]
water_penalty_per_hour = 1.5
harvest_penalty_per_hour = 2.0
good_min_score = 50.0
excellent_min_score = 65.0
incredible_min_score = 80.0
perfect_min_score = 95.0
max_luck_bonus = 10.0

[materials.coal]
spawn_weight = 45
required_hits = 2
break_probability = 0.0
orc_horde_probability = 0.0
minimum_dungeon_level = 1

[materials.lapis]
spawn_weight = 30
required_hits = 4
break_probability = 0.15
orc_horde_probability = 0.0
minimum_dungeon_level = 1

[materials.silver]
spawn_weight = 15
required_hits = 6
break_probability = 0.0
orc_horde_probability = 0.10
minimum_dungeon_level = 1

[materials.gold]
spawn_weight = 10
required_hits = 9
break_probability = 0.0
orc_horde_probability = 0.0
minimum_dungeon_level = 5

[prices.gold]
sell = 80

[prices.cow]
buy = 80
)toml";
}

void replace_once(std::string& text, const std::string& from, const std::string& to) {
    const std::size_t position = text.find(from);
    if (position == std::string::npos) {
        throw std::runtime_error("Expected text was not found in TOML fixture");
    }
    text.replace(position, from.size(), to);
}

}  // namespace

TEST(ConfigLoaderTest, LoadsValidConfigurationWithTypedKeys) {
    const TemporaryToml file("tpg_config_loader_valid.toml", valid_toml());

    const GameConfig config = ConfigLoader::load(file.get_path());

    EXPECT_EQ(config.game.day_speed, DaySpeed::MEDIUM);
    EXPECT_FLOAT_EQ(config.game.day_duration_seconds(), 840.0F);
    EXPECT_EQ(config.game.max_players, 4);
    EXPECT_FLOAT_EQ(config.player.initial_health, 100.0F);
    EXPECT_EQ(config.audio.sound_volume, 80);

    const EnemyStatsConfig& orc = config.enemies.at(EnemyType::ORC);
    EXPECT_FLOAT_EQ(orc.health, 70.0F);
    EXPECT_FLOAT_EQ(orc.damage, 20.0F);
    EXPECT_FLOAT_EQ(orc.speed, 35.0F);

    const EnemyStatsConfig& green_skull = config.enemies.at(EnemyType::SKULL_GREEN_FLAME);
    EXPECT_FLOAT_EQ(green_skull.speed, 12.5F);

    EXPECT_EQ(config.materials.at(MineralType::COAL).spawn_weight, 45);

    const MaterialConfig& gold = config.materials.at(MineralType::GOLD);
    EXPECT_EQ(gold.spawn_weight, 10);
    EXPECT_EQ(gold.required_hits, 9);
    EXPECT_EQ(gold.minimum_dungeon_level, 5);

    ASSERT_TRUE(config.prices.at("gold").sell_price.has_value());
    EXPECT_EQ(*config.prices.at("gold").sell_price, 80u);

    const AnimalConfig& cow = config.animals.at(AnimalType::COW);
    const AnimalConfig& chicken = config.animals.at(AnimalType::CHICKEN);

    EXPECT_EQ(cow.max_per_farm, 5);
    EXPECT_EQ(cow.production_interval_days, 2);
    EXPECT_EQ(cow.product_quantity, 1);
    EXPECT_FALSE(cow.drops_on_ground);

    EXPECT_EQ(chicken.production_interval_days, 1);
    EXPECT_EQ(chicken.product_quantity, 1);
    EXPECT_TRUE(chicken.drops_on_ground);

    const CropConfig& strawberry = config.crops.at(CropSpecies::STRAWBERRY);
    const CropConfig& potato = config.crops.at(CropSpecies::POTATO);

    EXPECT_EQ(strawberry.required_water_per_day, 2);
    EXPECT_EQ(strawberry.growth_days, 4);
    ASSERT_TRUE(strawberry.regrowth_days.has_value());
    EXPECT_EQ(*strawberry.regrowth_days, 2);

    EXPECT_EQ(potato.min_water_per_day, 1);
    EXPECT_FALSE(potato.regrowth_days.has_value());

    EXPECT_FLOAT_EQ(config.quality.water_penalty_per_hour, 1.5F);
    EXPECT_FLOAT_EQ(config.quality.harvest_penalty_per_hour, 2.0F);
    EXPECT_FLOAT_EQ(config.quality.good_min_score, 50.0F);
    EXPECT_FLOAT_EQ(config.quality.perfect_min_score, 95.0F);
    EXPECT_FLOAT_EQ(config.quality.max_luck_bonus, 10.0F);
}

TEST(ConfigLoaderTest, RejectsUnknownDaySpeed) {
    std::string contents = valid_toml();
    replace_once(contents, "day_speed = \"medium\"", "day_speed = \"turbo\"");
    const TemporaryToml file("tpg_config_loader_bad_speed.toml", contents);

    EXPECT_THROW(ConfigLoader::load(file.get_path()), std::runtime_error);
}

TEST(ConfigLoaderTest, RejectsNonPositiveEnemyHealth) {
    std::string contents = valid_toml();
    replace_once(contents, "health = 70.0", "health = -1.0");
    const TemporaryToml file("tpg_config_loader_bad_health.toml", contents);

    EXPECT_THROW(ConfigLoader::load(file.get_path()), std::runtime_error);
}

TEST(ConfigLoaderTest, RejectsMissingEnemySpeed) {
    std::string contents = valid_toml();
    replace_once(contents, "speed = 35.0\n", "");
    const TemporaryToml file("tpg_config_loader_missing_enemy_speed.toml", contents);

    EXPECT_THROW(ConfigLoader::load(file.get_path()), std::runtime_error);
}

TEST(ConfigLoaderTest, RejectsNonPositiveEnemySpeed) {
    std::string contents = valid_toml();
    replace_once(contents, "speed = 35.0", "speed = -5.0");
    const TemporaryToml file("tpg_config_loader_bad_enemy_speed.toml", contents);

    EXPECT_THROW(ConfigLoader::load(file.get_path()), std::runtime_error);
}

TEST(ConfigLoaderTest, RejectsProbabilityGreaterThanOne) {
    std::string contents = valid_toml();
    replace_once(contents, "break_probability = 0.15", "break_probability = 1.5");
    const TemporaryToml file("tpg_config_loader_bad_probability.toml", contents);

    EXPECT_THROW(ConfigLoader::load(file.get_path()), std::runtime_error);
}

TEST(ConfigLoaderTest, RejectsZeroSpawnWeight) {
    std::string contents = valid_toml();
    replace_once(contents, "spawn_weight = 45", "spawn_weight = 0");
    const TemporaryToml file("tpg_config_loader_zero_spawn_weight.toml", contents);

    EXPECT_THROW(ConfigLoader::load(file.get_path()), std::runtime_error);
}

TEST(ConfigLoaderTest, RejectsMissingSpawnWeight) {
    std::string contents = valid_toml();
    replace_once(contents, "spawn_weight = 45\n", "");
    const TemporaryToml file("tpg_config_loader_missing_spawn_weight.toml", contents);

    EXPECT_THROW(ConfigLoader::load(file.get_path()), std::runtime_error);
}

TEST(ConfigLoaderTest, RejectsUnknownEnemyType) {
    std::string contents = valid_toml();
    replace_once(contents, "[enemies.orc]", "[enemies.dragon]");
    const TemporaryToml file("tpg_config_loader_unknown_enemy.toml", contents);

    EXPECT_THROW(ConfigLoader::load(file.get_path()), std::runtime_error);
}

TEST(ConfigLoaderTest, RejectsMissingAnimalDropsOnGround) {
    std::string contents = valid_toml();
    replace_once(contents, "drops_on_ground = false\n", "");
    const TemporaryToml file("tpg_config_loader_missing_drops_on_ground.toml", contents);

    EXPECT_THROW(ConfigLoader::load(file.get_path()), std::runtime_error);
}

TEST(ConfigLoaderTest, RejectsNonBooleanAnimalDropsOnGround) {
    std::string contents = valid_toml();
    replace_once(contents, "drops_on_ground = false", "drops_on_ground = \"si\"");
    const TemporaryToml file("tpg_config_loader_bad_drops_on_ground.toml", contents);

    EXPECT_THROW(ConfigLoader::load(file.get_path()), std::runtime_error);
}

TEST(ConfigLoaderTest, RejectsZeroCropGrowthDays) {
    std::string contents = valid_toml();
    replace_once(contents, "growth_days = 4", "growth_days = 0");
    const TemporaryToml file("tpg_config_loader_bad_crop_growth.toml", contents);

    EXPECT_THROW(ConfigLoader::load(file.get_path()), std::runtime_error);
}

TEST(ConfigLoaderTest, RejectsMinWaterGreaterThanRequired) {
    std::string contents = valid_toml();
    replace_once(contents, "min_water_per_day = 1\ngrowth_days = 3",
                 "min_water_per_day = 3\ngrowth_days = 3");
    const TemporaryToml file("tpg_config_loader_bad_crop_min_water.toml", contents);

    EXPECT_THROW(ConfigLoader::load(file.get_path()), std::runtime_error);
}

TEST(ConfigLoaderTest, RejectsRegrowthGreaterThanGrowth) {
    std::string contents = valid_toml();
    replace_once(contents, "regrowth_days = 2", "regrowth_days = 5");
    const TemporaryToml file("tpg_config_loader_bad_crop_regrowth.toml", contents);

    EXPECT_THROW(ConfigLoader::load(file.get_path()), std::runtime_error);
}

TEST(ConfigLoaderTest, RejectsMissingCropWaterRequirement) {
    std::string contents = valid_toml();
    replace_once(contents, "required_water_per_day = 3\n", "");
    const TemporaryToml file("tpg_config_loader_missing_crop_water.toml", contents);

    EXPECT_THROW(ConfigLoader::load(file.get_path()), std::runtime_error);
}

TEST(ConfigLoaderTest, RejectsUnknownCropSpecies) {
    std::string contents = valid_toml();
    replace_once(contents, "[crops.potato]", "[crops.carrot]");
    const TemporaryToml file("tpg_config_loader_unknown_crop.toml", contents);

    EXPECT_THROW(ConfigLoader::load(file.get_path()), std::runtime_error);
}

TEST(ConfigLoaderTest, RejectsNegativeQualityPenalty) {
    std::string contents = valid_toml();
    replace_once(contents, "water_penalty_per_hour = 1.5", "water_penalty_per_hour = -1.0");
    const TemporaryToml file("tpg_config_loader_bad_quality_penalty.toml", contents);

    EXPECT_THROW(ConfigLoader::load(file.get_path()), std::runtime_error);
}

TEST(ConfigLoaderTest, RejectsQualityThresholdsOutOfOrder) {
    std::string contents = valid_toml();
    replace_once(contents, "excellent_min_score = 65.0", "excellent_min_score = 40.0");
    const TemporaryToml file("tpg_config_loader_bad_quality_order.toml", contents);

    EXPECT_THROW(ConfigLoader::load(file.get_path()), std::runtime_error);
}

TEST(ConfigLoaderTest, RejectsMissingQualityThreshold) {
    std::string contents = valid_toml();
    replace_once(contents, "perfect_min_score = 95.0\n", "");
    const TemporaryToml file("tpg_config_loader_missing_quality_threshold.toml", contents);

    EXPECT_THROW(ConfigLoader::load(file.get_path()), std::runtime_error);
}

TEST(ConfigLoaderTest, SaveDirDefaultsWhenThePersistenceSectionIsMissing) {
    const TemporaryToml file("tpg_config_loader_default_save_dir.toml", valid_toml());

    EXPECT_EQ(ConfigLoader::load(file.get_path()).persistence.save_dir, "saves");
}

TEST(ConfigLoaderTest, LoadsCustomSaveDir) {
    const std::string contents = valid_toml() + "\n[persistence]\nsave_dir = \"mis_partidas\"\n";
    const TemporaryToml file("tpg_config_loader_custom_save_dir.toml", contents);

    EXPECT_EQ(ConfigLoader::load(file.get_path()).persistence.save_dir, "mis_partidas");
}

TEST(ConfigLoaderTest, RejectsAnEmptySaveDir) {
    const std::string contents = valid_toml() + "\n[persistence]\nsave_dir = \"\"\n";
    const TemporaryToml file("tpg_config_loader_empty_save_dir.toml", contents);

    EXPECT_THROW(ConfigLoader::load(file.get_path()), std::runtime_error);
}
