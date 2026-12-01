#include "common/config/loaders/farming_loader.h"

#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>

#include "common/config/parsing/toml_reader.h"

namespace config_detail {

namespace {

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

}  // namespace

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

}  // namespace config_detail
