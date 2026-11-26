#ifndef ISAVE_STORE_H
#define ISAVE_STORE_H

#include <optional>
#include <string>
#include <vector>

#include "server/contracts/persistence/SaveData.h"

// Puerto de persistencia del servidor. La aplicación depende de esta interfaz; la implementación
// concreta que escribe en disco vive en `server/infrastructure/persistence/`.
class ISaveStore {
public:
    virtual ~ISaveStore() = default;

    virtual bool save(const SaveData& data) noexcept = 0;
    virtual std::optional<SaveData> load(const std::string& inviteCode) const = 0;
    virtual std::vector<SaveData> list() const = 0;
    virtual bool exists(const std::string& inviteCode) const = 0;
};

#endif  // ISAVE_STORE_H
