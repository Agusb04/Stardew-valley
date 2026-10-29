#ifndef LOBBY_COMMAND_H
#define LOBBY_COMMAND_H
#include "common/constants/lobby/LobbyResponses.h"
#include "common/constants/lobby/LobbyTexts.h"
#include "server/lobby/Lobby.h"
class Lobby;
class LobbyCommand {
public:
    virtual LobbyCommandResponse execute(Lobby& lobby) = 0;
    virtual ~LobbyCommand() = default;
};
#endif
