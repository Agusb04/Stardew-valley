#ifndef PROTOCOL_LIMITS_H
#define PROTOCOL_LIMITS_H

#include <cstddef>

// Límites del wire compartidos por servidor y cliente. El cliente los usa para no
// enviar strings que el servidor va a rechazar.
namespace ProtocolLimits {
inline constexpr std::size_t MAX_PLAYER_NAME_LENGTH = 32;
inline constexpr std::size_t MAX_GAME_NAME_LENGTH = 32;
inline constexpr std::size_t MAX_MAP_ID_LENGTH = 32;
inline constexpr std::size_t MAX_INVITE_CODE_LENGTH = 16;
inline constexpr std::size_t MAX_SESSION_TOKEN_LENGTH = 64;
}  // namespace ProtocolLimits

#endif  // PROTOCOL_LIMITS_H
