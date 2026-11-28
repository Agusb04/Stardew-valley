#include "server/model/map/worldMapCatalog.h"

#include <algorithm>
#include <cctype>
#include <exception>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "common/map/MapSerializer.h"
#include "common/map/MapValidator.h"

namespace {

constexpr const char* DEFAULT_ID = "default";
constexpr std::size_t MAX_PROBLEMS_IN_MESSAGE = 3;

}  // namespace

WorldMapCatalog::WorldMapCatalog(const MapsConfig& config, std::size_t maxPlayers):
        config(config), maxPlayers(maxPlayers) {}

std::string WorldMapCatalog::resolveId(const std::string& mapId) const {
    return (mapId.empty() || mapId == DEFAULT_ID) ? config.default_map : mapId;
}

bool WorldMapCatalog::isValidId(const std::string& mapId) {
    if (mapId.empty() || mapId.size() > MAX_ID_LENGTH) {
        return false;
    }
    return std::all_of(mapId.begin(), mapId.end(), [](char c) {
        const auto byte = static_cast<unsigned char>(c);
        return std::isalnum(byte) != 0 || c == '_' || c == '-';
    });
}

std::shared_ptr<const WorldMap> WorldMapCatalog::get(const std::string& mapId) {
    const std::string id = resolveId(mapId);
    if (!isValidId(id)) {
        throw MapLoadError("Identificador de mundo inválido");
    }

    {
        std::lock_guard<std::mutex> lock(mtx);
        const auto cached = loaded.find(id);
        if (cached != loaded.end()) {
            return cached->second;
        }
    }

    // Leer y validar desde disco no necesita el mutex: solo la inserción en la caché sí.
    const std::filesystem::path path = std::filesystem::path(config.dir) / (id + ".toml");
    if (!std::filesystem::exists(path)) {
        throw MapLoadError("No existe el mundo '" + id + "'");
    }

    WorldMap world;
    try {
        world = MapSerializer::load(path);
    } catch (const std::exception& error) {
        throw MapLoadError("No se pudo leer el mundo '" + id + "': " + error.what());
    }

    const std::vector<std::string> problems = MapValidator::validate(world, maxPlayers);
    if (!problems.empty()) {
        std::string message = "El mundo '" + id + "' no es jugable:";
        for (std::size_t i = 0; i < problems.size() && i < MAX_PROBLEMS_IN_MESSAGE; ++i) {
            message += " " + problems[i] + ";";
        }
        throw MapLoadError(message);
    }

    auto shared = std::make_shared<const WorldMap>(std::move(world));
    {
        std::lock_guard<std::mutex> lock(mtx);
        const auto again = loaded.find(id);
        if (again != loaded.end()) {
            return again->second;
        }
        loaded.emplace(id, shared);
    }
    return shared;
}
