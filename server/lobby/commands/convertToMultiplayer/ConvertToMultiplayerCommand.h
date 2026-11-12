#ifndef CONVERT_TO_MULTIPLAYER_COMMAND_H
#define CONVERT_TO_MULTIPLAYER_COMMAND_H

#include <cstdint>

#include "../LobbyCommand.h"

class ConvertToMultiplayerCommand: public LobbyCommand {
protected:
    uint16_t clientId;

public:
    explicit ConvertToMultiplayerCommand(uint16_t clientId): clientId(clientId) {}

    LobbyCommandResponse execute(Lobby& lobby) override;
};

#endif
