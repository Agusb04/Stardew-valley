#ifndef CREATE_GAME_COMMAND_H
#define CREATE_GAME_COMMAND_H

#include <cstdint>
#include <string>

#include "../../constants/lobby/LobbyResponses.h"
#include "../LobbyCommand.h"

class CreateGameCommand: public LobbyCommand {
protected:
    uint16_t clientId;
    std::string gameName;
    std::string playerName;
    uint8_t maxPlayers;

public:
    CreateGameCommand(uint16_t clientId, const std::string& gameName, const std::string& playerName,
                      uint8_t maxPlayers):
            clientId(clientId),
            gameName(gameName),
            playerName(playerName),
            maxPlayers(maxPlayers) {}

    LobbyCommandResponse execute(Lobby& lobby) override;
};

#endif