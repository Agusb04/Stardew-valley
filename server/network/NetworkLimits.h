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
}  // namespace NetworkLimits

#endif  // NETWORK_LIMITS_H
