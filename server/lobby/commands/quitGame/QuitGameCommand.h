#ifndef QUIT_GAME_COMMAND_H
#define QUIT_GAME_COMMAND_H

#include <cstdint>

#include "../LobbyCommand.h"

class QuitGameCommand: public LobbyCommand {
protected:
    uint16_t clientId;

public:
    explicit QuitGameCommand(uint16_t clientId): clientId(clientId) {}

    LobbyCommandResponse execute(Lobby& lobby) override;
};

#endif
