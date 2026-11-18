#ifndef CREATE_GAME_RESULT_H
#define CREATE_GAME_RESULT_H

#include <cstdint>
#include <string>

#include "common/constants/lobby/GameResultCode.h"

struct CreateGameResult {
    GameResultCode code;
    uint16_t gameId{0};
    std::string inviteCode;    // código que otros jugadores usan para unirse
    std::string sessionToken;  // prueba de identidad del creador para reconectarse
    uint8_t maxPlayers{0};     // tamaño efectivo de la partida (ya acotado por el servidor)
};

#endif
