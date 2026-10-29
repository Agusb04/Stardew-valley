#ifndef CREATE_GAME_RESULT_H
#define CREATE_GAME_RESULT_H

#include "GameResultCode.h"

struct CreateGameResult {
    GameResultCode code;
    uint16_t gameId{0};
};

#endif
