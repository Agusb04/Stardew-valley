#ifndef COMMON_CONFIG_LOADERS_ECONOMY_LOADER_H
#define COMMON_CONFIG_LOADERS_ECONOMY_LOADER_H

#include "common/config/game_config.h"
#include <toml++/toml.hpp>

namespace config_detail {

void load_prices(const toml::table& root, GameConfig& config);

}  // namespace config_detail

#endif  // COMMON_CONFIG_LOADERS_ECONOMY_LOADER_H
