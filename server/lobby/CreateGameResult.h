#ifndef CREATE_GAME_RESULT_H
#define CREATE_GAME_RESULT_H

#include <cstdint>
#include <string>

#include "common/constants/lobby/GameResultCode.h"

struct CreateGameResult {
    GameResultCode code;
    uint16_t gameId{0};
    std::string inviteCode;    
    std::string sessionToken;  
    uint8_t maxPlayers{0};     
};

#endif
