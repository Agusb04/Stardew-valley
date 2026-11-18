#ifndef LOBBY_COMMAND_H
#define LOBBY_COMMAND_H
#include "common/constants/lobby/LobbyTexts.h"
#include "server/lobby/Lobby.h"
#include "server/lobby/LobbyResponses.h"
class Lobby;
class LobbyCommand {
public:
    virtual LobbyCommandResponse execute(Lobby& lobby) = 0;
    virtual ~LobbyCommand() = default;
};
#endif
