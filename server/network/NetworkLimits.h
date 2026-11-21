#ifndef NETWORK_LIMITS_H
#define NETWORK_LIMITS_H

#include <cstddef>

namespace NetworkLimits {
// Tope de comandos pendientes por partida. Si se llena, el cliente que los envía se
// desconecta: ningún cliente legítimo genera tantos comandos entre dos ticks.
inline constexpr std::size_t MAX_PENDING_COMMANDS = 1024;

// Tope de partidas simultáneas en el lobby. Las partidas sin jugadores conectados se conservan
// (se puede volver con el token de sesión), así que cuentan para el tope.
inline constexpr std::size_t MAX_GAMES = 256;
}  // namespace NetworkLimits

#endif  // NETWORK_LIMITS_H
