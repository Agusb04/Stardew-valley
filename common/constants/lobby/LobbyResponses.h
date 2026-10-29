#ifndef LOBBY_RESPONSES_H
#define LOBBY_RESPONSES_H

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "GameInfo.h"
#include "GameResultCode.h"

struct LobbyCommandResponse {
    bool success;
    GameResultCode code;
    std::string message;
    std::optional<uint16_t> gameId;
    std::optional<std::vector<GameInfo>> games;
};

#endif
