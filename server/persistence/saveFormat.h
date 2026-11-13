#pragma once

#include <cstdint>
#include <string_view>

namespace SaveFormat {

inline constexpr std::uint32_t SCHEMA_VERSION = 1;
inline constexpr std::string_view ROOT_DIRECTORY = "saves";
inline constexpr std::string_view FILE_PREFIX = "game_";
inline constexpr std::string_view FILE_EXTENSION = ".save";

}  // namespace SaveFormat
