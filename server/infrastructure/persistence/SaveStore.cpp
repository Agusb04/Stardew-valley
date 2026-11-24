#include "server/infrastructure/persistence/SaveStore.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "server/contracts/persistence/SaveError.h"
#include "server/lobby/InviteCodeFormat.h"

namespace {
constexpr const char* SAVE_EXTENSION = ".toml";
constexpr const char* TEMP_SUFFIX = ".tmp";
}  // namespace

SaveStore::SaveStore(std::filesystem::path directory): dir(std::move(directory)) {}

bool SaveStore::isValidInviteCode(const std::string& inviteCode) {
    if (inviteCode.size() != InviteCodeFormat::LENGTH) {
        return false;
    }
    return std::all_of(inviteCode.begin(), inviteCode.end(), [](char c) {
        return InviteCodeFormat::ALPHABET.find(c) != std::string_view::npos;
    });
}

std::filesystem::path SaveStore::pathFor(const std::string& inviteCode) const {
    return dir / (inviteCode + SAVE_EXTENSION);
}

bool SaveStore::save(const SaveData& data) noexcept {
    try {
        if (!isValidInviteCode(data.inviteCode)) {
            std::cerr << "No se guarda la partida: código de invitación inválido." << std::endl;
            return false;
        }

        std::filesystem::create_directories(dir);
        const std::filesystem::path finalPath = pathFor(data.inviteCode);
        std::filesystem::path tempPath = finalPath;
        tempPath += TEMP_SUFFIX;

        {
            std::ofstream out(tempPath, std::ios::binary | std::ios::trunc);
            if (!out) {
                std::cerr << "No se pudo abrir " << tempPath << " para guardar." << std::endl;
                return false;
            }
            out << SaveCodec::encode(data) << '\n';
            out.flush();
            if (!out) {
                std::cerr << "No se pudo escribir " << tempPath << "." << std::endl;
                std::error_code ignored;
                std::filesystem::remove(tempPath, ignored);
                return false;
            }
        }

        // rename() reemplaza el destino de forma atómica: nunca queda un archivo a medias.
        std::filesystem::rename(tempPath, finalPath);
        return true;
    } catch (const std::exception& error) {
        std::cerr << "Error guardando la partida: " << error.what() << std::endl;
        return false;
    }
}

bool SaveStore::exists(const std::string& inviteCode) const {
    if (!isValidInviteCode(inviteCode)) {
        return false;
    }
    std::error_code error;
    return std::filesystem::is_regular_file(pathFor(inviteCode), error);
}

std::optional<SaveData> SaveStore::load(const std::string& inviteCode) const {
    if (!exists(inviteCode)) {
        return std::nullopt;
    }
    toml::table table;
    try {
        table = toml::parse_file(pathFor(inviteCode).string());
    } catch (const toml::parse_error& error) {
        throw SaveError(std::string("Guardado ilegible (") + inviteCode +
                        "): " + std::string(error.description()));
    }
    SaveData data = SaveCodec::decode(table);
    if (data.inviteCode != inviteCode) {
        throw SaveError("Guardado inconsistente: el código del archivo no coincide con su nombre");
    }
    return data;
}

std::vector<SaveData> SaveStore::list() const {
    std::vector<SaveData> saves;
    std::error_code error;
    std::size_t skipped = 0;
    if (!std::filesystem::is_directory(dir, error)) {
        return saves;
    }

    for (const std::filesystem::directory_entry& entry:
         std::filesystem::directory_iterator(dir, error)) {
        if (error) {
            break;
        }
        if (!entry.is_regular_file() || entry.path().extension() != SAVE_EXTENSION) {
            continue;
        }

        const std::string inviteCode = entry.path().stem().string();
        if (!isValidInviteCode(inviteCode)) {
            continue;
        }

        try {
            const std::optional<SaveData> savedData = load(inviteCode);
            if (savedData.has_value()) {
                saves.push_back(*savedData);
            }
        } catch (const SaveError&) {
            // Partidas guardadas con una versión de formato anterior: se omiten del listado.
            ++skipped;
        }
    }
    if (skipped > 0) {
        std::cerr << "Se omitieron " << skipped
                  << " partidas guardadas con un formato incompatible." << std::endl;
    }

    std::sort(saves.begin(), saves.end(), [](const SaveData& left, const SaveData& right) {
        return left.inviteCode < right.inviteCode;
    });
    return saves;
}
