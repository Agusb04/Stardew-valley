#include "common/config/loaders/community_loader.h"

#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "common/config/parsing/toml_reader.h"

namespace config_detail {

namespace {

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

}  // namespace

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

}  // namespace config_detail
