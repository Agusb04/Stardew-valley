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
    std::optional<uint16_t> gameId;
    std::optional<std::string> inviteCode;    
    std::optional<std::string> sessionToken;  
    std::optional<uint8_t> maxPlayers{};      
    std::optional<uint16_t> playerId{};
    std::optional<std::vector<SavedGameInfo>> savedGames{};  // LIST_SAVED_GAMES
};

#endif
