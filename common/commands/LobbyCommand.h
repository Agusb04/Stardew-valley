#ifndef LOBBY_COMMAND_H
#define LOBBY_COMMAND_H
#include "../constants/lobby/LobbyResponses.h"
class Lobby;
class LobbyCommand {
public:
    virtual LobbyCommandResponse execute(Lobby& lobby) = 0;
    virtual ~LobbyCommand() = default;
};
#endif
