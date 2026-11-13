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
#include <utility>
#include <vector>

#include "server/persistence/saveFormat.h"

namespace {

std::string makeSaveFileName(std::uint16_t gameId) {
    return std::string(SaveFormat::FILE_PREFIX) + std::to_string(gameId) +
           std::string(SaveFormat::FILE_EXTENSION);
}

bool isSaveFile(const std::filesystem::path& path) {
    if (!std::filesystem::is_regular_file(path)) {
        return false;
    }

    const std::string fileName = path.filename().string();
    const std::string prefix(SaveFormat::FILE_PREFIX);
    const std::string extension(SaveFormat::FILE_EXTENSION);
    return fileName.size() > prefix.size() + extension.size() && fileName.starts_with(prefix) &&
           fileName.ends_with(extension);
}

void requireGood(const std::ofstream& output, const std::filesystem::path& path) {
    if (!output.good()) {
        throw std::runtime_error("Could not write save file: " + path.string());
    }
}

void writeSaveFile(const std::filesystem::path& path, const SavedGameMetadata& metadata) {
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
    output.flush();
    requireGood(output, path);
}

struct ParsedSaveFile {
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

bool parseQuotedField(std::istringstream& input, std::optional<std::string>& destination) {
    std::string value;
    if (!(input >> std::quoted(value))) {
        return false;
    }
    destination = std::move(value);
    return true;
}

bool parseLine(const std::string& line, ParsedSaveFile& parsed) {
    std::istringstream input(line);
    std::string key;
    if (!(input >> key)) {
        return true;
    }

    if (key == "game_name") {
        return parseQuotedField(input, parsed.gameName);
    }
    if (key == "owner_name") {
        return parseQuotedField(input, parsed.ownerName);
    }
    if (key == "invite_code") {
        return parseQuotedField(input, parsed.inviteCode);
    }
    if (key == "map_id") {
        return parseQuotedField(input, parsed.mapId);
    }

    if (key != "schema_version" && key != "game_id" && key != "is_multiplayer" &&
        key != "max_players" && key != "day_number") {
        // Las cards siguientes agregan el estado completo al mismo archivo. El lector de
        // metadata ignora campos que todavía no conoce para poder seguir listando partidas.
        return true;
    }

    std::string token;
    if (!(input >> token)) {
        return false;
    }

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

    std::uint64_t value = 0;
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

std::optional<SavedGameMetadata> parseSaveFile(std::istream& input) {
    ParsedSaveFile parsed;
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

std::filesystem::path SaveManager::saveFilePath(std::uint16_t gameId) const {
    return rootDirectory / makeSaveFileName(gameId);
}

void SaveManager::rewriteSave(const SavedGameMetadata& metadata) const {
    std::filesystem::create_directories(rootDirectory);
    writeSaveFile(saveFilePath(metadata.info.id), metadata);
}

std::optional<SavedGameMetadata> SaveManager::readSaveFile(
        const std::filesystem::path& path) const {
    std::ifstream input(path, std::ios::binary);
    if (!input.is_open()) {
        return std::nullopt;
    }
    return parseSaveFile(input);
}

std::vector<SavedGameMetadata> SaveManager::listSavedGames() const {
    std::vector<SavedGameMetadata> games;
    if (!std::filesystem::exists(rootDirectory)) {
        return games;
    }

    for (const auto& entry: std::filesystem::directory_iterator(rootDirectory)) {
        if (!isSaveFile(entry.path())) {
            continue;
        }

        const std::optional<SavedGameMetadata> metadata = readSaveFile(entry.path());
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
    return readSaveFile(saveFilePath(gameId));
}
