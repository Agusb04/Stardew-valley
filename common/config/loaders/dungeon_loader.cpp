#include "common/config/loaders/dungeon_loader.h"

#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>

#include "common/config/parsing/toml_reader.h"

namespace config_detail {

namespace {

EnemyType parse_enemy_type(std::string_view value) {
    static const std::unordered_map<std::string_view, EnemyType> enemy_types{
            {"skeleton", EnemyType::SKELETON},
            {"orc", EnemyType::ORC},
            {"vampire_male", EnemyType::VAMPIRE_MALE},
            {"vampire_female", EnemyType::VAMPIRE_FEMALE},
            {"skull_blue_flame", EnemyType::SKULL_BLUE_FLAME},
            {"skull_green_flame", EnemyType::SKULL_GREEN_FLAME},
    };

    const auto enemy = enemy_types.find(value);
    if (enemy == enemy_types.end()) {
        throw std::runtime_error("Unknown enemy type '[enemies." + std::string(value) + "]'");
    }
    return enemy->second;
}

MineralType parse_mineral_type(std::string_view value) {
    static const std::unordered_map<std::string_view, MineralType> mineral_types{
            {"coal", MineralType::COAL},
            {"lapis", MineralType::LAPIS},
            {"silver", MineralType::SILVER},
            {"gold", MineralType::GOLD},
    };

    const auto mineral = mineral_types.find(value);
    if (mineral == mineral_types.end()) {
        throw std::runtime_error("Unknown material type '[materials." + std::string(value) + "]'");
    }
    return mineral->second;
}

}  // namespace

void load_enemies(const toml::table& root, GameConfig& config) {
    const toml::table& enemies = require_table(root, "enemies");

    for (const auto& [name, node]: enemies) {
        const toml::table* enemy = node.as_table();
        if (enemy == nullptr) {
            throw std::runtime_error("Every entry in [enemies] must be a table");
        }

        const std::string enemy_name{name.str()};
        const std::string context = "[enemies." + enemy_name + "]";
        const EnemyType enemy_type = parse_enemy_type(enemy_name);

        EnemyStatsConfig stats;
        stats.health = require_number(*enemy, "health", context);
        stats.damage = require_number(*enemy, "damage", context);
        stats.speed = require_number(*enemy, "speed", context);
        stats.gold_min =
                checked_uint32(require_integer(*enemy, "gold_min", context), context + ".gold_min");
        stats.gold_max =
                checked_uint32(require_integer(*enemy, "gold_max", context), context + ".gold_max");

        if (enemy->contains("spawn_probability")) {
            stats.spawn_probability = require_number(*enemy, "spawn_probability", context);
            require_probability(stats.spawn_probability, context + ".spawn_probability");
        }
        if (enemy->contains("minimum_dungeon_level")) {
            stats.minimum_dungeon_level =
                    checked_uint8(require_integer(*enemy, "minimum_dungeon_level", context),
                                  context + ".minimum_dungeon_level");
        }

        require_positive(stats.health, context + ".health");
        require_positive(stats.speed, context + ".speed");
        if (stats.damage < 0.0F) {
            throw std::runtime_error(context + ".damage cannot be negative");
        }
        if (stats.gold_min > stats.gold_max) {
            throw std::runtime_error(context + ".gold_min cannot be greater than gold_max");
        }

        config.enemies.emplace(enemy_type, stats);
    }

    if (config.enemies.empty()) {
        throw std::runtime_error("[enemies] must contain at least one enemy");
    }
}

void load_materials(const toml::table& root, GameConfig& config) {
    const toml::table& materials = require_table(root, "materials");

    for (const auto& [name, node]: materials) {
        const toml::table* material = node.as_table();
        if (material == nullptr) {
            throw std::runtime_error("Every entry in [materials] must be a table");
        }

        const std::string material_name{name.str()};
        const std::string context = "[materials." + material_name + "]";
        const MineralType mineral_type = parse_mineral_type(material_name);

        MaterialConfig values;
        values.spawn_weight = checked_uint16(require_integer(*material, "spawn_weight", context),
                                             context + ".spawn_weight", 1);
        values.required_hits = checked_uint8(require_integer(*material, "required_hits", context),
                                             context + ".required_hits", 1);
        values.break_probability = require_number(*material, "break_probability", context);
        values.orc_horde_probability = require_number(*material, "orc_horde_probability", context);
        values.minimum_dungeon_level =
                checked_uint8(require_integer(*material, "minimum_dungeon_level", context),
                              context + ".minimum_dungeon_level", 1);

        require_probability(values.break_probability, context + ".break_probability");
        require_probability(values.orc_horde_probability, context + ".orc_horde_probability");

        config.materials.emplace(mineral_type, values);
    }

    if (config.materials.empty()) {
        throw std::runtime_error("[materials] must contain at least one material");
    }
}

}  // namespace config_detail
