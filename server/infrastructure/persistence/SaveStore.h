#ifndef SAVE_STORE_H
#define SAVE_STORE_H

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "server/contracts/persistence/ISaveStore.h"
#include "server/contracts/persistence/SaveData.h"
#include "server/infrastructure/persistence/SaveCodec.h"

// Guarda y carga partidas en disco: un archivo `<CODIGO>.toml` por partida dentro de `directory`,
// donde CODIGO es su código de invitación.
class SaveStore: public ISaveStore {
private:
    std::filesystem::path dir;

    std::filesystem::path pathFor(const std::string& inviteCode) const;

public:
    explicit SaveStore(std::filesystem::path directory);

    static bool isValidInviteCode(const std::string& inviteCode);

    bool save(const SaveData& data) noexcept override;

  
    std::optional<SaveData> load(const std::string& inviteCode) const override;

    
    std::vector<SaveData> list() const override;

    bool exists(const std::string& inviteCode) const override;

    const std::filesystem::path& directory() const { return dir; }
};

#endif  // SAVE_STORE_H
