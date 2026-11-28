#ifndef COMMON_CONFIG_PARSING_TOML_READER_H
#define COMMON_CONFIG_PARSING_TOML_READER_H

#include <cstdint>
#include <limits>
#include <string>
#include <string_view>

#include <toml++/toml.hpp>

namespace config_detail {

const toml::table& require_table(const toml::table& root, std::string_view name);
std::int64_t require_integer(const toml::table& table, std::string_view key,
                             std::string_view context);
float require_number(const toml::table& table, std::string_view key, std::string_view context);
std::string require_string(const toml::table& table, std::string_view key,
                           std::string_view context);
bool require_bool(const toml::table& table, std::string_view key, std::string_view context);
std::uint8_t checked_uint8(std::int64_t value, std::string_view field, std::int64_t minimum = 0,
                           std::int64_t maximum = std::numeric_limits<std::uint8_t>::max());
std::uint16_t checked_uint16(std::int64_t value, std::string_view field, std::int64_t minimum = 0);
std::uint32_t checked_uint32(std::int64_t value, std::string_view field);
void require_positive(float value, std::string_view field);
void require_probability(float value, std::string_view field);

}  // namespace config_detail

#endif  // COMMON_CONFIG_PARSING_TOML_READER_H
