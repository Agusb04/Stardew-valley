#ifndef ERROR_MESSAGES_H
#define ERROR_MESSAGES_H

#include <string>

namespace LobbyTexts {
// Lobby
inline constexpr const char* GAME_NOT_FOUND = "Partida no encontrada";
inline constexpr const char* GAME_FULL = "La partida está llena";
inline constexpr const char* GAME_ALREADY_EXISTS = "La partida ya existe";
inline constexpr const char* INVALID_INVITE_CODE = "Código de invitación inválido";
inline constexpr const char* INVALID_SESSION = "Sesión inválida para reconectar";
inline constexpr const char* GAME_CREATION_FAILED = "Error al crear la partida";
inline constexpr const char* INVALID_MAP = "El mundo pedido no existe o no es válido";

// Jugador
inline constexpr const char* PLAYER_NOT_FOUND = "Jugador no encontrado";
inline constexpr const char* PLAYER_ALREADY_EXISTS = "El jugador ya está en la partida";

// General
inline constexpr const char* OK = "OK";
inline constexpr const char* INVALID_OPERATION = "Operación inválida";

}  // namespace LobbyTexts

#endif
