#ifndef JOIN_GAME_RESULT_H
#define JOIN_GAME_RESULT_H

#include <cstdint>
#include <string>

#include "common/constants/lobby/GameResultCode.h"

struct JoinGameResult {
    GameResultCode code;
    uint16_t gameId{0};
    std::string sessionToken;  // prueba de identidad para reconectarse más tarde
};

#endif
