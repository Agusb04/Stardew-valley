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

    // Un código es válido si tiene exactamente 6 caracteres del alfabeto del Lobby (mayúsculas).
    // Se valida antes de armar cualquier ruta, así un código manipulado no sale de la carpeta.
    static bool isValidInviteCode(const std::string& inviteCode);

    // Escribe `<CODIGO>.toml.tmp` y lo renombra sobre el definitivo: ante un fallo el guardado
    // anterior queda intacto. Devuelve false (y loguea en stderr) si no pudo guardar.
    bool save(const SaveData& data) noexcept override;

    // nullopt si el código no es válido o no hay archivo. Lanza SaveError si el archivo está
    // corrupto o es de otra versión (el archivo no se modifica).
    std::optional<SaveData> load(const std::string& inviteCode) const override;

    // Devuelve todas las partidas válidas persistidas. Archivos temporales, nombres inválidos o
    // saves corruptos se ignoran; los corruptos se reportan por stderr y se conservan intactos.
    std::vector<SaveData> list() const override;

    bool exists(const std::string& inviteCode) const override;

    const std::filesystem::path& directory() const { return dir; }
};

#endif  // SAVE_STORE_H
