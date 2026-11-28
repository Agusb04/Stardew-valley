#include "common/config/config_loader.h"

#include <stdexcept>
#include <string>

#include "common/config/loaders/community_loader.h"
#include "common/config/loaders/dungeon_loader.h"
#include "common/config/loaders/economy_loader.h"
#include "common/config/loaders/farming_loader.h"
#include "common/config/loaders/game_rules_loader.h"
#include "common/config/loaders/runtime_loader.h"
#include <toml++/toml.hpp>

GameConfig ConfigLoader::load(const std::filesystem::path& path) {
    try {
        const toml::table root = toml::parse_file(path.string());

        GameConfig config;
        config_detail::load_game_rules(root, config);
        config_detail::load_player(root, config);
        config_detail::load_audio(root, config);
        config_detail::load_persistence(root, config);
        config_detail::load_maps(root, config);
        config_detail::load_enemies(root, config);
        config_detail::load_materials(root, config);
        config_detail::load_prices(root, config);
        config_detail::load_animals(root, config);
        config_detail::load_crops(root, config);
        config_detail::load_quality(root, config);
        config_detail::load_community(root, config);
        return config;
    } catch (const toml::parse_error& error) {
        throw std::runtime_error("Could not parse TOML file '" + path.string() +
                                 "': " + std::string(error.what()));
    }
}
