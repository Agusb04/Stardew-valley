#ifndef LIST_GAMES_COMMAND_H
#define LIST_GAMES_COMMAND_H
#include <string>

#include "../../constants/lobby/LobbyResponses.h"
#include "../LobbyCommand.h"
class ListGamesCommand: public LobbyCommand {
protected:
    uint16_t clientId;

public:
    explicit ListGamesCommand(uint16_t clientId): clientId(clientId) {}
    LobbyCommandResponse execute(Lobby& lobby) override;
};
#endif
