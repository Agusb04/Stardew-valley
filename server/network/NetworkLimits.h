#ifndef NETWORK_LIMITS_H
#define NETWORK_LIMITS_H

#include <cstddef>

namespace NetworkLimits {
// Tope de comandos pendientes por partida. Si se llena, el cliente que los envía se
// desconecta: ningún cliente legítimo genera tantos comandos entre dos ticks.
inline constexpr std::size_t MAX_PENDING_COMMANDS = 1024;

// Token bucket por conexión: ráfaga máxima y comandos sostenidos por segundo.
inline constexpr double COMMAND_BURST = 60.0;
inline constexpr double COMMANDS_PER_SECOND = 120.0;

// Largo máximo (en bytes) de los strings de los pedidos de lobby. Un pedido que declara más se
// trata como violación de protocolo y la conexión se cierra, sin reservar memoria para el string.
inline constexpr std::size_t MAX_PLAYER_NAME_LENGTH = 32;
inline constexpr std::size_t MAX_GAME_NAME_LENGTH = 32;
inline constexpr std::size_t MAX_MAP_ID_LENGTH = 32;
inline constexpr std::size_t MAX_INVITE_CODE_LENGTH = 16;
inline constexpr std::size_t MAX_SESSION_TOKEN_LENGTH = 64;

// Tope de partidas simultáneas en el lobby. Las partidas sin jugadores conectados se conservan
// (se puede volver con el token de sesión), así que cuentan para el tope.
inline constexpr std::size_t MAX_GAMES = 256;
}  // namespace NetworkLimits

#endif  // NETWORK_LIMITS_H
