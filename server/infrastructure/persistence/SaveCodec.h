#ifndef SAVE_CODEC_H
#define SAVE_CODEC_H

#include "server/contracts/persistence/SaveData.h"
#include "server/contracts/persistence/SaveError.h"
#include <toml++/toml.hpp>

namespace SaveCodec {

toml::table encode(const SaveData& data);

// Lanza SaveError ante un campo faltante, de tipo inválido o fuera de rango, o si la versión no es
// SAVE_FORMAT_VERSION.
SaveData decode(const toml::table& table);

}  // namespace SaveCodec

#endif  // SAVE_CODEC_H
