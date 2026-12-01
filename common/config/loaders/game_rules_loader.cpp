#include "common/config/loaders/game_rules_loader.h"

#include <cstdint>
#include <stdexcept>
#include <string>

#include "common/config/parsing/toml_reader.h"

namespace config_detail {

namespace {

DaySpeed parse_day_speed(const std::string& value) {
    if (value == "slow") {
        return DaySpeed::SLOW;
    }
    if (value == "medium") {
        return DaySpeed::MEDIUM;
    }
    if (value == "fast") {
        return DaySpeed::FAST;
    }

    throw std::runtime_error("game.day_speed must be 'slow', 'medium' or 'fast'");
}

}  // namespace

void load_game_rules(const toml::table& root, GameConfig& config) {
    const toml::table& game = require_table(root, "game");
    const toml::table& day_duration = require_table(game, "day_duration");

    config.game.day_speed = parse_day_speed(require_string(game, "day_speed", "[game]"));
    config.game.max_players =
            checked_uint16(require_integer(game, "max_players", "[game]"), "game.max_players", 1);

    config.game.day_duration.slow_seconds =
            require_number(day_duration, "slow", "[game.day_duration]");
    config.game.day_duration.medium_seconds =
            require_number(day_duration, "medium", "[game.day_duration]");
    config.game.day_duration.fast_seconds =
            require_number(day_duration, "fast", "[game.day_duration]");

    require_positive(config.game.day_duration.slow_seconds, "game.day_duration.slow");
    require_positive(config.game.day_duration.medium_seconds, "game.day_duration.medium");
    require_positive(config.game.day_duration.fast_seconds, "game.day_duration.fast");
}

void load_player(const toml::table& root, GameConfig& config) {
    const toml::table& player = require_table(root, "player");

    config.player.initial_health = require_number(player, "initial_health", "[player]");
    config.player.initial_energy = require_number(player, "initial_energy", "[player]");
    config.player.weapon_damage = require_number(player, "weapon_damage", "[player]");
    config.player.movement_speed = require_number(player, "movement_speed", "[player]");
    config.player.action_energy_cost = require_number(player, "action_energy_cost", "[player]");
    if (player.contains("merchant_energy_cost")) {
        config.player.merchant_energy_cost =
                require_number(player, "merchant_energy_cost", "[player]");
        if (config.player.merchant_energy_cost < 0.0F) {
            throw std::runtime_error("player.merchant_energy_cost cannot be negative");
        }
    }
    config.player.initial_gold_min = checked_uint32(
            require_integer(player, "initial_gold_min", "[player]"), "player.initial_gold_min");
    config.player.initial_gold_max = checked_uint32(
            require_integer(player, "initial_gold_max", "[player]"), "player.initial_gold_max");
    config.player.run_speed_multiplier = require_number(player, "run_speed_multiplier", "[player]");
    if (player.contains("health_regen_per_second")) {
        config.player.health_regen_per_second =
                require_number(player, "health_regen_per_second", "[player]");
        if (config.player.health_regen_per_second < 0.0F) {
            throw std::runtime_error("player.health_regen_per_second cannot be negative");
        }
    }
    if (player.contains("health_regen_delay_seconds")) {
        config.player.health_regen_delay_seconds =
                require_number(player, "health_regen_delay_seconds", "[player]");
        if (config.player.health_regen_delay_seconds < 0.0F) {
            throw std::runtime_error("player.health_regen_delay_seconds cannot be negative");
        }
    }
    require_positive(config.player.initial_health, "player.initial_health");
    require_positive(config.player.initial_energy, "player.initial_energy");
    require_positive(config.player.weapon_damage, "player.weapon_damage");
    require_positive(config.player.movement_speed, "player.movement_speed");
    require_positive(config.player.action_energy_cost, "player.action_energy_cost");
    require_positive(config.player.run_speed_multiplier, "player.run_speed_multiplier");
    if (config.player.initial_gold_min > config.player.initial_gold_max) {
        throw std::runtime_error("player.initial_gold_min cannot be greater than initial_gold_max");
    }
}

}  // namespace config_detail
