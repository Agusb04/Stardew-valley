#include "common/config/config_loader.h"

#include <filesystem>
#include <fstream>
#include <random>
#include <stdexcept>
#include <string>
#include <system_error>

#include "gtest/gtest.h"
#include <toml++/toml.hpp>

namespace {

const std::filesystem::path CONFIG_PATH =
        std::filesystem::path(TALLER_SOURCE_DIR) / "config/game.toml";

class ConfigLoaderTest: public ::testing::Test {
protected:
    std::filesystem::path directory;

    void SetUp() override {
        std::random_device random;
        do {
            directory = std::filesystem::temp_directory_path() /
                        ("tpg-config-test-" + std::to_string(random()));
        } while (!std::filesystem::create_directory(directory));
    }

    void TearDown() override {
        std::error_code error;
        std::filesystem::remove_all(directory, error);
    }

    std::filesystem::path save(const toml::table& root) const {
        const auto path = directory / "game.toml";
        std::ofstream output(path);
        output << root;
        output.close();
        if (!output) {
            throw std::runtime_error("Could not write test configuration");
        }
        return path;
    }
};

TEST_F(ConfigLoaderTest, LoadsAllDomains) {
    const GameConfig config = ConfigLoader::load(CONFIG_PATH);
    EXPECT_EQ(config.game.day_speed, DaySpeed::MEDIUM);
    EXPECT_EQ(config.game.max_players, 4);
    EXPECT_GT(config.player.initial_health, 0.0F);
    EXPECT_LE(config.audio.music_volume, 100);
    EXPECT_FALSE(config.persistence.save_dir.empty());
    EXPECT_FALSE(config.maps.default_map.empty());
    EXPECT_GT(config.enemies.at(EnemyType::SKELETON).health, 0.0F);
    EXPECT_GT(config.materials.at(MineralType::COAL).spawn_weight, 0);
    EXPECT_GT(config.animals.at(AnimalType::COW).product_quantity, 0);
    EXPECT_GT(config.crops.at(CropSpecies::STRAWBERRY).growth_days, 0);
    EXPECT_FALSE(config.prices.empty());
    EXPECT_LT(config.quality.good_min_score, config.quality.perfect_min_score);
    ASSERT_FALSE(config.community.crops.empty());
    EXPECT_EQ(config.community.crops.front().item, ItemId::STRAWBERRY);
    EXPECT_EQ(config.community.crops.front().min_quality, QualityLevel::INCREDIBLE);
    EXPECT_FALSE(config.community.metals.empty());
    EXPECT_FALSE(config.community.animal_products.empty());
    EXPECT_GT(config.community.money_required, 0U);
}

TEST_F(ConfigLoaderTest, OptionalSectionsKeepDefaults) {
    auto root = toml::parse_file(CONFIG_PATH.string());
    root.erase("persistence");
    root.erase("maps");
    auto& player = *root["player"].as_table();
    player.erase("merchant_energy_cost");
    player.erase("health_regen_per_second");
    player.erase("health_regen_delay_seconds");
    const GameConfig config = ConfigLoader::load(save(root));
    const GameConfig defaults;
    EXPECT_EQ(config.persistence.save_dir, defaults.persistence.save_dir);
    EXPECT_EQ(config.maps.dir, defaults.maps.dir);
    EXPECT_EQ(config.maps.default_map, defaults.maps.default_map);
    EXPECT_FLOAT_EQ(config.player.merchant_energy_cost, defaults.player.merchant_energy_cost);
    EXPECT_FLOAT_EQ(config.player.health_regen_per_second, defaults.player.health_regen_per_second);
    EXPECT_FLOAT_EQ(config.player.health_regen_delay_seconds,
                    defaults.player.health_regen_delay_seconds);
}

TEST_F(ConfigLoaderTest, RejectsMissingRequiredSection) {
    auto root = toml::parse_file(CONFIG_PATH.string());
    root.erase("community");
    EXPECT_THROW(ConfigLoader::load(save(root)), std::runtime_error);
}

TEST_F(ConfigLoaderTest, RejectsWrongTypeAndOutOfRangeVolume) {
    auto root = toml::parse_file(CONFIG_PATH.string());
    auto& audio = *root["audio"].as_table();
    audio.insert_or_assign("music_volume", "invalid");
    EXPECT_THROW(ConfigLoader::load(save(root)), std::runtime_error);
    audio.insert_or_assign("music_volume", 101);
    EXPECT_THROW(ConfigLoader::load(save(root)), std::runtime_error);
    audio.insert_or_assign("music_volume", -1);
    EXPECT_THROW(ConfigLoader::load(save(root)), std::runtime_error);
}

TEST_F(ConfigLoaderTest, RejectsInvalidDomainRules) {
    auto root = toml::parse_file(CONFIG_PATH.string());
    root["game"].as_table()->insert_or_assign("day_speed", "invalid");
    EXPECT_THROW(ConfigLoader::load(save(root)), std::runtime_error);
    root = toml::parse_file(CONFIG_PATH.string());
    root["community"].as_table()->insert_or_assign("money_required", 0);
    EXPECT_THROW(ConfigLoader::load(save(root)), std::runtime_error);
    root = toml::parse_file(CONFIG_PATH.string());
    root["enemies"]["skeleton"].as_table()->insert_or_assign("spawn_probability", 1.1);
    EXPECT_THROW(ConfigLoader::load(save(root)), std::runtime_error);
}

TEST_F(ConfigLoaderTest, WrapsTomlSyntaxErrors) {
    const auto path = directory / "invalid.toml";
    std::ofstream output(path);
    output << "[invalid\n";
    output.close();
    EXPECT_THROW(ConfigLoader::load(path), std::runtime_error);
}

}  // namespace
