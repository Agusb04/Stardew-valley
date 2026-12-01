#include "common/config/parsing/toml_reader.h"

#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace config_detail {
namespace {

float checked_float(double value, std::string_view key, std::string_view context) {
    if (!std::isfinite(value) ||
        std::fabs(value) > static_cast<double>(std::numeric_limits<float>::max())) {
        throw std::runtime_error("Value out of range for '" + std::string(key) + "' in " +
                                 std::string(context));
    }
    return static_cast<float>(value);
}

}  // namespace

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

std::uint8_t checked_uint8(std::int64_t value, std::string_view field, std::int64_t minimum,
                           std::int64_t maximum) {
    if (value < minimum || value > maximum) {
        throw std::runtime_error("Value out of range for '" + std::string(field) + "'");
    }
    return static_cast<std::uint8_t>(value);
}

std::uint16_t checked_uint16(std::int64_t value, std::string_view field, std::int64_t minimum) {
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

}  // namespace config_detail
