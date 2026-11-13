#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "common/constants/lobby/GameInfo.h"

struct SavedGameMetadata {
    GameInfo info;
    std::string inviteCode;
    std::uint32_t dayNumber{1};
};

class SaveManager {
private:
    std::filesystem::path rootDirectory;

    std::filesystem::path saveFilePath(std::uint16_t gameId) const;
    std::optional<SavedGameMetadata> readSaveFile(const std::filesystem::path& path) const;

public:
    explicit SaveManager(std::filesystem::path rootDirectory);

    // Cada partida vive en un único archivo. Cada guardado reemplaza por completo
    // el contenido anterior; la serialización completa del estado se agrega en la
    // card correspondiente sin cambiar este layout.
    void rewriteSave(const SavedGameMetadata& metadata) const;

    std::vector<SavedGameMetadata> listSavedGames() const;
    std::optional<SavedGameMetadata> loadMetadata(std::uint16_t gameId) const;

    const std::filesystem::path& getRootDirectory() const { return rootDirectory; }
};
