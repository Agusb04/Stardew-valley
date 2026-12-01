#ifndef NETWORK_LIMITS_H
#define NETWORK_LIMITS_H

#include <cstddef>

namespace NetworkLimits {
inline constexpr std::size_t MAX_PENDING_COMMANDS = 1024;
inline constexpr std::size_t MAX_GAMES = 256;
}  // namespace NetworkLimits

#endif  // NETWORK_LIMITS_H
