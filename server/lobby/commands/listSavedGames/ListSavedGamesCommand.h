#ifndef LIST_SAVED_GAMES_COMMAND_H
#define LIST_SAVED_GAMES_COMMAND_H

#include <cstdint>

#include "../LobbyCommand.h"

class ListSavedGamesCommand: public LobbyCommand {
    uint16_t clientId;

public:
    explicit ListSavedGamesCommand(uint16_t clientId): clientId(clientId) {}
    LobbyCommandResponse execute(Lobby& lobby) override;
};

#endif  // LIST_SAVED_GAMES_COMMAND_H
