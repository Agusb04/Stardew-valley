#ifndef COMMON_CONFIG_GAME_CONFIG_H
#define COMMON_CONFIG_GAME_CONFIG_H

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>

enum class DaySpeed : std::uint8_t {
    SLOW,
    MEDIUM,
    FAST,
};

enum class SpawnFrequency : std::uint8_t {
    HIGH,
    MEDIUM,
    LOW,
    VERY_LOW,
};

struct GameRulesConfig {
    DaySpeed day_speed{DaySpeed::MEDIUM};
    std::uint16_t max_players{4};
};

struct PlayerConfig {
    double initial_health{100.0};
    double initial_energy{100.0};
    double weapon_damage{10.0};
};

struct AudioConfig {
    std::uint8_t sound_volume{100};
    std::uint8_t music_volume{100};
};

struct EnemyStatsConfig {
    double health{0.0};
    double damage{0.0};
};

struct MaterialConfig {
    SpawnFrequency spawn_frequency{SpawnFrequency::HIGH};
    std::uint8_t required_hits{1};
    double break_probability{0.0};
    double orc_horde_probability{0.0};
    std::uint8_t minimum_dungeon_level{1};
};

struct PriceConfig {
    std::optional<std::uint32_t> buy_price;
    std::optional<std::uint32_t> sell_price;
};

struct GameConfig {
    GameRulesConfig game;
    PlayerConfig player;
    AudioConfig audio;

    std::unordered_map<std::string, EnemyStatsConfig> enemies;
    std::unordered_map<std::string, MaterialConfig> materials;
    std::unordered_map<std::string, PriceConfig> prices;
};

#endif  // COMMON_CONFIG_GAME_CONFIG_H
