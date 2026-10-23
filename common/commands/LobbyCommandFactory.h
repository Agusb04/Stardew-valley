#ifndef LOBBY_COMMAND_FACTORY_H
#define LOBBY_COMMAND_FACTORY_H
#include "../constants/lobby/LobbyOperation.h"

#include "CommandFactoryBase.h"
#include "LobbyCommand.h"

class LobbyCommandFactory: public CommandFactoryBase<LobbyCommand, LobbyOperation> {
    static std::unique_ptr<LobbyCommand> createJoinGameCommand(uint16_t clientId,
                                                               Protocol& protocol);
    static std::unique_ptr<LobbyCommand> createCreateGameCommand(uint16_t clientId,
                                                                 Protocol& protocol);
    static std::unique_ptr<LobbyCommand> createListGamesCommand(uint16_t clientId,
                                                                Protocol& protocol);

public:
    LobbyCommandFactory();
};

#endif