#ifndef COMMON_CONFIG_CONFIG_LOADER_H
#define COMMON_CONFIG_CONFIG_LOADER_H

#include <filesystem>

#include "common/config/game_config.h"

class ConfigLoader {
public:
    static GameConfig load(const std::filesystem::path& path);
};

#endif  // COMMON_CONFIG_CONFIG_LOADER_H
