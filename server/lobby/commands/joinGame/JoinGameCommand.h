#ifndef JOIN_GAME_COMMAND_H
#define JOIN_GAME_COMMAND_H
#include <string>

#include "../LobbyCommand.h"
#include "common/constants/lobby/LobbyResponses.h"
class JoinGameCommand: public LobbyCommand {
protected:
    uint16_t clientId;
    uint16_t gameId;
    std::string playerName;

public:
    JoinGameCommand(uint16_t clientId, uint16_t gameId, const std::string& playerName):
            clientId(clientId), gameId(gameId), playerName(playerName) {}

    LobbyCommandResponse execute(Lobby& lobby) override;
};
#endif
