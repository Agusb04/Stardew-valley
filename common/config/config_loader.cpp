#include "common/config/config_loader.h"

#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include <toml++/toml.hpp>

namespace {

const toml::table& require_table(const toml::table& root, std::string_view name) {
    const toml::table* table = root[name].as_table();
    if (table == nullptr) {
        throw std::runtime_error("Missing TOML table [" + std::string(name) + "]");
    }
    return *table;
}

std::int64_t require_integer(const toml::table& table, std::string_view key,
                             std::string_view context) {
    const std::optional<std::int64_t> value = table[key].value<std::int64_t>();
    if (!value.has_value()) {
        throw std::runtime_error("Missing or invalid integer '" + std::string(key) + "' in " +
                                 std::string(context));
    }
    return *value;
}

float checked_float(double value, std::string_view key, std::string_view context) {
    if (!std::isfinite(value) ||
        std::fabs(value) > static_cast<double>(std::numeric_limits<float>::max())) {
        throw std::runtime_error("Value out of range for '" + std::string(key) + "' in " +
                                 std::string(context));
    }
    return static_cast<float>(value);
}

float require_number(const toml::table& table, std::string_view key, std::string_view context) {
    if (const auto value = table[key].value<double>(); value.has_value()) {
        return checked_float(*value, key, context);
    }

    if (const auto integer = table[key].value<std::int64_t>(); integer.has_value()) {
        return checked_float(static_cast<double>(*integer), key, context);
    }

    throw std::runtime_error("Missing or invalid number '" + std::string(key) + "' in " +
                             std::string(context));
}

std::string require_string(const toml::table& table, std::string_view key,
                           std::string_view context) {
    const std::optional<std::string> value = table[key].value<std::string>();
    if (!value.has_value()) {
        throw std::runtime_error("Missing or invalid string '" + std::string(key) + "' in " +
                                 std::string(context));
    }
    return *value;
}

bool require_bool(const toml::table& table, std::string_view key, std::string_view context) {
    const std::optional<bool> value = table[key].value<bool>();
    if (!value.has_value()) {
        throw std::runtime_error("Missing or invalid boolean '" + std::string(key) + "' in " +
                                 std::string(context));
    }
    return *value;
}

std::uint8_t checked_uint8(std::int64_t value, std::string_view field, std::int64_t minimum = 0,
                           std::int64_t maximum = std::numeric_limits<std::uint8_t>::max()) {
    if (value < minimum || value > maximum) {
        throw std::runtime_error("Value out of range for '" + std::string(field) + "'");
    }
    return static_cast<std::uint8_t>(value);
}

std::uint16_t checked_uint16(std::int64_t value, std::string_view field, std::int64_t minimum = 0) {
    if (value < minimum || value > std::numeric_limits<std::uint16_t>::max()) {
        throw std::runtime_error("Value out of range for '" + std::string(field) + "'");
    }
    return static_cast<std::uint16_t>(value);
}

std::uint32_t checked_uint32(std::int64_t value, std::string_view field) {
    if (value < 0 ||
        static_cast<std::uint64_t>(value) > std::numeric_limits<std::uint32_t>::max()) {
        throw std::runtime_error("Value out of range for '" + std::string(field) + "'");
    }
    return static_cast<std::uint32_t>(value);
}

void require_positive(float value, std::string_view field) {
    if (value <= 0.0F) {
        throw std::runtime_error("'" + std::string(field) + "' must be greater than zero");
    }
}

void require_probability(float value, std::string_view field) {
    if (value < 0.0F || value > 1.0F) {
        throw std::runtime_error("'" + std::string(field) + "' must be between 0 and 1");
    }
}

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
AnimalType parse_animal_type(std::string_view value) {
    static const std::unordered_map<std::string_view, AnimalType> animal_types{
            {"cow", AnimalType::COW},
            {"chicken", AnimalType::CHICKEN},
    };

    const auto animal = animal_types.find(value);
    if (animal == animal_types.end()) {
        throw std::runtime_error("Unknown animal type '[animals." + std::string(value) + "]'");
    }
    return animal->second;
}

CropSpecies parse_crop_species(std::string_view value) {
    static const std::unordered_map<std::string_view, CropSpecies> crop_species{
            {"strawberry", CropSpecies::STRAWBERRY},
            {"green_onion", CropSpecies::GREEN_ONION},
            {"potato", CropSpecies::POTATO},
            {"pumpkin", CropSpecies::PUMPKIN},
    };

    const auto crop = crop_species.find(value);
    if (crop == crop_species.end()) {
        throw std::runtime_error("Unknown crop species '[crops." + std::string(value) + "]'");
    }
    return crop->second;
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

ItemId parse_bundle_item(std::string_view value, std::string_view context) {
    static const std::unordered_map<std::string_view, ItemId> bundle_items{
            {"coal", ItemId::COAL},
            {"lapis", ItemId::LAPIS},
            {"silver", ItemId::SILVER},
            {"gold", ItemId::GOLD},
            {"strawberry", ItemId::STRAWBERRY},
            {"green_onion", ItemId::GREEN_ONION},
            {"potato", ItemId::POTATO},
            {"pumpkin", ItemId::PUMPKIN},
            {"milk", ItemId::MILK},
            {"egg", ItemId::EGG},
    };

    const auto item = bundle_items.find(value);
    if (item == bundle_items.end()) {
        throw std::runtime_error("Unknown item '" + std::string(value) + "' in " +
                                 std::string(context));
    }
    return item->second;
}

QualityLevel parse_quality_level(std::string_view value, std::string_view context) {
    static const std::unordered_map<std::string_view, QualityLevel> qualities{
            {"base", QualityLevel::BASE},           {"good", QualityLevel::GOOD},
            {"excellent", QualityLevel::EXCELLENT}, {"incredible", QualityLevel::INCREDIBLE},
            {"perfect", QualityLevel::PERFECT},
    };

    const auto quality = qualities.find(value);
    if (quality == qualities.end()) {
        throw std::runtime_error("Unknown quality '" + std::string(value) + "' in " +
                                 std::string(context));
    }
    return quality->second;
}

std::vector<BundleItemConfig> load_bundle_items(const toml::table& community,
                                                std::string_view bundle_name) {
    const std::string section = "[[community." + std::string(bundle_name) + "]]";
    const toml::array* entries = community[bundle_name].as_array();
    if (entries == nullptr || entries->empty()) {
        throw std::runtime_error("Missing or empty " + section);
    }

    std::vector<BundleItemConfig> items;
    for (const toml::node& node: *entries) {
        const toml::table* entry = node.as_table();
        if (entry == nullptr) {
            throw std::runtime_error("Every entry in " + section + " must be a table");
        }

        BundleItemConfig values;
        values.item = parse_bundle_item(require_string(*entry, "item", section), section);
        values.quantity = checked_uint8(require_integer(*entry, "quantity", section),
                                        section + ".quantity", 1);
        values.min_quality =
                parse_quality_level(require_string(*entry, "min_quality", section), section);
        items.push_back(values);
    }
    return items;
}

void load_community(const toml::table& root, GameConfig& config) {
    const toml::table& community = require_table(root, "community");
    CommunityConfig& values = config.community;

    values.crops = load_bundle_items(community, "crops");
    values.metals = load_bundle_items(community, "metals");
    values.animal_products = load_bundle_items(community, "animal_products");

    values.money_required =
            checked_uint32(require_integer(community, "money_required", "[community]"),
                           "community.money_required");
    values.skeleton_streak =
            checked_uint8(require_integer(community, "skeleton_streak", "[community]"),
                          "community.skeleton_streak", 1);
    values.orc_horde_kills =
            checked_uint8(require_integer(community, "orc_horde_kills", "[community]"),
                          "community.orc_horde_kills", 1);
    if (values.money_required == 0) {
        throw std::runtime_error("community.money_required must be greater than zero");
    }
}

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

void load_audio(const toml::table& root, GameConfig& config) {
    const toml::table& audio = require_table(root, "audio");

    config.audio.sound_volume = checked_uint8(require_integer(audio, "sound_volume", "[audio]"),
                                              "audio.sound_volume", 0, 100);
    config.audio.music_volume = checked_uint8(require_integer(audio, "music_volume", "[audio]"),
                                              "audio.music_volume", 0, 100);
}

// Sección opcional: si falta, se usa la carpeta por defecto.
void load_persistence(const toml::table& root, GameConfig& config) {
    if (root.get("persistence") == nullptr) {
        return;
    }
    const toml::table& persistence = require_table(root, "persistence");
    std::string save_dir = require_string(persistence, "save_dir", "[persistence]");
    if (save_dir.empty()) {
        throw std::runtime_error("persistence.save_dir no puede estar vacío");
    }
    config.persistence.save_dir = std::move(save_dir);
}

// Sección opcional: si falta, se usan la carpeta y el mundo por defecto.
void load_maps(const toml::table& root, GameConfig& config) {
    if (root.get("maps") == nullptr) {
        return;
    }
    const toml::table& maps = require_table(root, "maps");
    std::string dir = require_string(maps, "dir", "[maps]");
    std::string default_map = require_string(maps, "default_map", "[maps]");
    if (dir.empty()) {
        throw std::runtime_error("maps.dir no puede estar vacío");
    }
    if (default_map.empty()) {
        throw std::runtime_error("maps.default_map no puede estar vacío");
    }
    config.maps.dir = std::move(dir);
    config.maps.default_map = std::move(default_map);
}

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

void load_animals(const toml::table& root, GameConfig& config) {
    const toml::table& animals = require_table(root, "animals");

    for (const auto& [name, node]: animals) {
        const toml::table* animal = node.as_table();
        if (animal == nullptr) {
            throw std::runtime_error("Every entry in [animals] must be a table");
        }

        const std::string animal_name{name.str()};
        const std::string context = "[animals." + animal_name + "]";
        const AnimalType animal_type = parse_animal_type(animal_name);

        AnimalConfig values;
        values.max_per_farm = checked_uint8(require_integer(*animal, "max_per_farm", context),
                                            context + ".max_per_farm", 1);
        values.production_interval_days =
                checked_uint8(require_integer(*animal, "production_interval_days", context),
                              context + ".production_interval_days", 1);
        values.product_quantity =
                checked_uint8(require_integer(*animal, "product_quantity", context),
                              context + ".product_quantity", 1);
        values.drops_on_ground = require_bool(*animal, "drops_on_ground", context);

        config.animals.emplace(animal_type, values);
    }

    if (config.animals.empty()) {
        throw std::runtime_error("[animals] must contain at least one animal");
    }
}

void load_crops(const toml::table& root, GameConfig& config) {
    const toml::table& crops = require_table(root, "crops");

    for (const auto& [name, node]: crops) {
        const toml::table* crop = node.as_table();
        if (crop == nullptr) {
            throw std::runtime_error("Every entry in [crops] must be a table");
        }

        const std::string crop_name{name.str()};
        const std::string context = "[crops." + crop_name + "]";
        const CropSpecies species = parse_crop_species(crop_name);

        CropConfig values;
        values.required_water_per_day =
                checked_uint8(require_integer(*crop, "required_water_per_day", context),
                              context + ".required_water_per_day", 1);
        values.min_water_per_day =
                checked_uint8(require_integer(*crop, "min_water_per_day", context),
                              context + ".min_water_per_day", 1);
        values.growth_days = checked_uint8(require_integer(*crop, "growth_days", context),
                                           context + ".growth_days", 1);

        if (values.min_water_per_day > values.required_water_per_day) {
            throw std::runtime_error(context + ".min_water_per_day cannot be greater than "
                                               "required_water_per_day");
        }

        // Opcional: solo los cultivos de multicosecha lo definen
        if (crop->contains("regrowth_days")) {
            const std::uint8_t regrowth =
                    checked_uint8(require_integer(*crop, "regrowth_days", context),
                                  context + ".regrowth_days", 1);
            if (regrowth > values.growth_days) {
                throw std::runtime_error(context +
                                         ".regrowth_days cannot be greater than growth_days");
            }
            values.regrowth_days = regrowth;
        }

        config.crops.emplace(species, values);
    }

    if (config.crops.empty()) {
        throw std::runtime_error("[crops] must contain at least one crop");
    }
}

void load_quality(const toml::table& root, GameConfig& config) {
    const toml::table& quality = require_table(root, "quality");

    QualityConfig& values = config.quality;
    values.water_penalty_per_hour = require_number(quality, "water_penalty_per_hour", "[quality]");
    values.harvest_penalty_per_hour =
            require_number(quality, "harvest_penalty_per_hour", "[quality]");
    values.good_min_score = require_number(quality, "good_min_score", "[quality]");
    values.excellent_min_score = require_number(quality, "excellent_min_score", "[quality]");
    values.incredible_min_score = require_number(quality, "incredible_min_score", "[quality]");
    values.perfect_min_score = require_number(quality, "perfect_min_score", "[quality]");
    values.max_luck_bonus = require_number(quality, "max_luck_bonus", "[quality]");

    if (values.water_penalty_per_hour < 0.0F || values.harvest_penalty_per_hour < 0.0F ||
        values.max_luck_bonus < 0.0F) {
        throw std::runtime_error("[quality] penalties and max_luck_bonus cannot be negative");
    }

    // Cada nivel tiene que exigir más puntaje que el anterior
    if (!(values.good_min_score < values.excellent_min_score &&
          values.excellent_min_score < values.incredible_min_score &&
          values.incredible_min_score < values.perfect_min_score)) {
        throw std::runtime_error("[quality] score thresholds must be strictly increasing");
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

void load_prices(const toml::table& root, GameConfig& config) {
    const toml::table& prices = require_table(root, "prices");

    for (const auto& [name, node]: prices) {
        const toml::table* price_table = node.as_table();
        if (price_table == nullptr) {
            throw std::runtime_error("Every entry in [prices] must be a table");
        }

        PriceConfig price;
        if (const auto buy = (*price_table)["buy"].value<std::int64_t>(); buy.has_value()) {
            price.buy_price = checked_uint32(*buy, "prices." + std::string(name.str()) + ".buy");
        }
        if (const auto sell = (*price_table)["sell"].value<std::int64_t>(); sell.has_value()) {
            price.sell_price = checked_uint32(*sell, "prices." + std::string(name.str()) + ".sell");
        }

        if (!price.buy_price.has_value() && !price.sell_price.has_value()) {
            throw std::runtime_error("[prices." + std::string(name.str()) +
                                     "] must define buy and/or sell");
        }

        config.prices.emplace(std::string(name.str()), price);
    }

    if (config.prices.empty()) {
        throw std::runtime_error("[prices] must contain at least one product");
    }
}

}  // namespace

GameConfig ConfigLoader::load(const std::filesystem::path& path) {
    try {
        const toml::table root = toml::parse_file(path.string());

        GameConfig config;
        load_game_rules(root, config);
        load_player(root, config);
        load_audio(root, config);
        load_persistence(root, config);
        load_maps(root, config);
        load_enemies(root, config);
        load_materials(root, config);
        load_prices(root, config);
        load_animals(root, config);
        load_crops(root, config);
        load_quality(root, config);
        load_community(root, config);
        return config;
    } catch (const toml::parse_error& error) {
        throw std::runtime_error("Could not parse TOML file '" + path.string() +
                                 "': " + std::string(error.what()));
    }
}
