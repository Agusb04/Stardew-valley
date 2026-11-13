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

    std::filesystem::path gameDirectory(std::uint16_t gameId) const;
    void ensureComponentFiles(const std::filesystem::path& directory) const;
    std::optional<SavedGameMetadata> readMainFile(const std::filesystem::path& path) const;

public:
    explicit SaveManager(std::filesystem::path rootDirectory);

    // Prepara el layout multiarchivo de una partida y escribe su archivo principal.
    // No serializa todavía el estado completo de los componentes.
    void initializeSave(const SavedGameMetadata& metadata) const;

    // Reescribe game.save desde cero; nunca agrega contenido al archivo anterior.
    void rewriteMainFile(const SavedGameMetadata& metadata) const;

    std::vector<SavedGameMetadata> listSavedGames() const;
    std::optional<SavedGameMetadata> loadMetadata(std::uint16_t gameId) const;

    const std::filesystem::path& getRootDirectory() const { return rootDirectory; }
};
