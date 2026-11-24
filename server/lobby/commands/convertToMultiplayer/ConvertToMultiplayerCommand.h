#ifndef CONVERT_TO_MULTIPLAYER_COMMAND_H
#define CONVERT_TO_MULTIPLAYER_COMMAND_H

#include <cstdint>

#include "../LobbyCommand.h"

class ConvertToMultiplayerCommand: public LobbyCommand {
protected:
    uint16_t clientId;
    uint8_t maxPlayers;

public:
    ConvertToMultiplayerCommand(uint16_t clientId, uint8_t maxPlayers):
            clientId(clientId), maxPlayers(maxPlayers) {}

    LobbyCommandResponse execute(Lobby& lobby) override;
};

#endif
