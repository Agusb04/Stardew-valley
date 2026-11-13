#include "server/persistence/saveManager.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <istream>
#include <limits>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "server/persistence/saveFormat.h"

namespace {

std::filesystem::path makeGameDirectoryName(std::uint16_t gameId) {
    return "game_" + std::to_string(gameId);
}

void requireGood(const std::ofstream& output, const std::filesystem::path& path) {
    if (!output.good()) {
        throw std::runtime_error("Could not write save file: " + path.string());
    }
}

void writeComponentFile(const std::filesystem::path& path, std::string_view component) {
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output.is_open()) {
        throw std::runtime_error("Could not open save file: " + path.string());
    }

    output << "schema_version " << SaveFormat::SCHEMA_VERSION << '\n';
    output << "component " << std::quoted(std::string(component)) << '\n';
    output.flush();
    requireGood(output, path);
}

void writeMainFile(const std::filesystem::path& path, const SavedGameMetadata& metadata) {
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output.is_open()) {
        throw std::runtime_error("Could not open save file: " + path.string());
    }

    output << "schema_version " << SaveFormat::SCHEMA_VERSION << '\n';
    output << "game_id " << metadata.info.id << '\n';
    output << "game_name " << std::quoted(metadata.info.gameName) << '\n';
    output << "owner_name " << std::quoted(metadata.info.ownerName) << '\n';
    output << "invite_code " << std::quoted(metadata.inviteCode) << '\n';
    output << "is_multiplayer " << (metadata.info.isMultiplayer ? 1 : 0) << '\n';
    output << "max_players " << static_cast<unsigned int>(metadata.info.maxPlayers) << '\n';
    output << "map_id " << std::quoted(metadata.info.mapId) << '\n';
    output << "day_number " << metadata.dayNumber << '\n';
    for (const auto& component: SaveFormat::COMPONENT_FILES) {
        output << "file " << std::quoted(std::string(component.key)) << ' '
               << std::quoted(std::string(component.fileName)) << '\n';
    }
    output.flush();
    requireGood(output, path);
}

struct ParsedMainFile {
    std::optional<std::uint32_t> schemaVersion;
    std::optional<std::uint16_t> gameId;
    std::optional<std::string> gameName;
    std::optional<std::string> ownerName;
    std::optional<std::string> inviteCode;
    std::optional<bool> isMultiplayer;
    std::optional<std::uint8_t> maxPlayers;
    std::optional<std::string> mapId;
    std::optional<std::uint32_t> dayNumber;
};

bool parseUnsigned(const std::string& token, std::uint64_t maximum, std::uint64_t& result) {
    try {
        std::size_t consumed = 0;
        const std::uint64_t value = std::stoull(token, &consumed);
        if (consumed != token.size() || value > maximum) {
            return false;
        }
        result = value;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool parseLine(const std::string& line, ParsedMainFile& parsed) {
    std::istringstream input(line);
    std::string key;
    if (!(input >> key)) {
        return true;
    }

    if (key == "file") {
        std::string component;
        std::string fileName;
        return static_cast<bool>(input >> std::quoted(component) >> std::quoted(fileName));
    }

    if (key == "game_name" || key == "owner_name" || key == "invite_code" || key == "map_id") {
        std::string value;
        if (!(input >> std::quoted(value))) {
            return false;
        }
        if (key == "game_name") {
            parsed.gameName = std::move(value);
        } else if (key == "owner_name") {
            parsed.ownerName = std::move(value);
        } else if (key == "invite_code") {
            parsed.inviteCode = std::move(value);
        } else {
            parsed.mapId = std::move(value);
        }
        return true;
    }

    std::string token;
    if (!(input >> token)) {
        return false;
    }

    std::uint64_t value = 0;
    if (key == "is_multiplayer") {
        if (token == "0") {
            parsed.isMultiplayer = false;
            return true;
        }
        if (token == "1") {
            parsed.isMultiplayer = true;
            return true;
        }
        return false;
    }

    if (key == "schema_version") {
        if (!parseUnsigned(token, std::numeric_limits<std::uint32_t>::max(), value)) {
            return false;
        }
        parsed.schemaVersion = static_cast<std::uint32_t>(value);
    } else if (key == "game_id") {
        if (!parseUnsigned(token, std::numeric_limits<std::uint16_t>::max(), value) || value == 0) {
            return false;
        }
        parsed.gameId = static_cast<std::uint16_t>(value);
    } else if (key == "max_players") {
        if (!parseUnsigned(token, std::numeric_limits<std::uint8_t>::max(), value) || value == 0) {
            return false;
        }
        parsed.maxPlayers = static_cast<std::uint8_t>(value);
    } else if (key == "day_number") {
        if (!parseUnsigned(token, std::numeric_limits<std::uint32_t>::max(), value) || value == 0) {
            return false;
        }
        parsed.dayNumber = static_cast<std::uint32_t>(value);
    }
    return true;
}

std::optional<SavedGameMetadata> parseMainFile(std::istream& input) {
    ParsedMainFile parsed;
    std::string line;
    while (std::getline(input, line)) {
        if (!parseLine(line, parsed)) {
            return std::nullopt;
        }
    }

    if (!parsed.schemaVersion.has_value() || *parsed.schemaVersion != SaveFormat::SCHEMA_VERSION ||
        !parsed.gameId.has_value() || !parsed.gameName.has_value() ||
        !parsed.ownerName.has_value() || !parsed.inviteCode.has_value() ||
        !parsed.isMultiplayer.has_value() || !parsed.maxPlayers.has_value() ||
        !parsed.mapId.has_value() || !parsed.dayNumber.has_value()) {
        return std::nullopt;
    }

    SavedGameMetadata metadata;
    metadata.info.id = *parsed.gameId;
    metadata.info.gameName = *parsed.gameName;
    metadata.info.ownerName = *parsed.ownerName;
    metadata.info.isMultiplayer = *parsed.isMultiplayer;
    metadata.info.maxPlayers = *parsed.maxPlayers;
    metadata.info.currentPlayers = 0;
    metadata.info.mapId = *parsed.mapId;
    metadata.inviteCode = *parsed.inviteCode;
    metadata.dayNumber = *parsed.dayNumber;
    return metadata;
}

}  // namespace

SaveManager::SaveManager(std::filesystem::path rootDirectory):
        rootDirectory(std::move(rootDirectory)) {
    if (this->rootDirectory.empty()) {
        throw std::invalid_argument("Save root directory cannot be empty");
    }
    std::filesystem::create_directories(this->rootDirectory);
}

std::filesystem::path SaveManager::gameDirectory(std::uint16_t gameId) const {
    return rootDirectory / makeGameDirectoryName(gameId);
}

void SaveManager::ensureComponentFiles(const std::filesystem::path& directory) const {
    for (const auto& component: SaveFormat::COMPONENT_FILES) {
        const std::filesystem::path path = directory / component.fileName;
        if (!std::filesystem::exists(path)) {
            writeComponentFile(path, component.key);
        }
    }
}

void SaveManager::initializeSave(const SavedGameMetadata& metadata) const {
    const std::filesystem::path directory = gameDirectory(metadata.info.id);
    std::filesystem::create_directories(directory);
    ensureComponentFiles(directory);
    rewriteMainFile(metadata);
}

void SaveManager::rewriteMainFile(const SavedGameMetadata& metadata) const {
    const std::filesystem::path directory = gameDirectory(metadata.info.id);
    std::filesystem::create_directories(directory);
    ensureComponentFiles(directory);
    writeMainFile(directory / SaveFormat::MAIN_FILE, metadata);
}

std::optional<SavedGameMetadata> SaveManager::readMainFile(
        const std::filesystem::path& path) const {
    std::ifstream input(path, std::ios::binary);
    if (!input.is_open()) {
        return std::nullopt;
    }
    return parseMainFile(input);
}

std::vector<SavedGameMetadata> SaveManager::listSavedGames() const {
    std::vector<SavedGameMetadata> games;
    if (!std::filesystem::exists(rootDirectory)) {
        return games;
    }

    for (const auto& entry: std::filesystem::directory_iterator(rootDirectory)) {
        if (!entry.is_directory()) {
            continue;
        }

        const std::filesystem::path mainFile = entry.path() / SaveFormat::MAIN_FILE;
        if (!std::filesystem::is_regular_file(mainFile)) {
            continue;
        }

        const std::optional<SavedGameMetadata> metadata = readMainFile(mainFile);
        if (metadata.has_value()) {
            games.push_back(*metadata);
        }
    }

    std::sort(games.begin(), games.end(),
              [](const SavedGameMetadata& left, const SavedGameMetadata& right) {
                  return left.info.id < right.info.id;
              });
    return games;
}

std::optional<SavedGameMetadata> SaveManager::loadMetadata(std::uint16_t gameId) const {
    return readMainFile(gameDirectory(gameId) / SaveFormat::MAIN_FILE);
}
