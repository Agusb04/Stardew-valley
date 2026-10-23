#ifndef LOBBY_RESPONSES_H
#define LOBBY_RESPONSES_H

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../constants/ErrorCode.h"
#include "../constants/ErrorMessages.h"
#include "../lobby/GameInfo.h"

struct LobbyCommandResponse {
    bool success;
    ErrorCode errorCode;
    std::string message;
    std::optional<uint16_t> gameId;
    std::optional<std::vector<GameInfo>> games;
};

#endif
