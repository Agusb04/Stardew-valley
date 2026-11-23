#ifndef LOBBY_RESPONSES_H
#define LOBBY_RESPONSES_H

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "common/constants/lobby/GameInfo.h"
#include "common/constants/lobby/GameResultCode.h"

struct LobbyCommandResponse {
    bool success;
    GameResultCode code;
    std::string message;
    std::optional<uint16_t> gameId;
    std::optional<std::vector<GameInfo>> games;
    std::optional<std::string> inviteCode;    // solo en CREATE_GAME exitoso
    std::optional<std::string> sessionToken;  // en CREATE_GAME y JOIN_GAME exitosos
    std::optional<uint8_t> maxPlayers{};      // tamaño efectivo de la partida (solo CREATE_GAME)
    std::optional<uint16_t> playerId{};
    std::optional<std::vector<SavedGameInfo>> savedGames{};  // LIST_SAVED_GAMES
};

#endif
