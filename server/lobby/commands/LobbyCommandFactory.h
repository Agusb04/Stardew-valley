#ifndef LOBBY_COMMAND_FACTORY_H
#define LOBBY_COMMAND_FACTORY_H
#include <memory>

#include "LobbyCommand.h"
#include "common/constants/lobby/LobbyOperation.h"
#include "server/commands/CommandFactoryBase.h"

class LobbyCommandFactory: public CommandFactoryBase<LobbyCommand, LobbyOperation> {
    static std::unique_ptr<LobbyCommand> createJoinGameCommand(uint16_t clientId,
                                                               Protocol& protocol);
    static std::unique_ptr<LobbyCommand> createCreateGameCommand(uint16_t clientId,
                                                                 Protocol& protocol);
    static std::unique_ptr<LobbyCommand> createListGamesCommand(uint16_t clientId, Protocol&);
    static std::unique_ptr<LobbyCommand> createListSavedGamesCommand(uint16_t clientId, Protocol&);
    static std::unique_ptr<LobbyCommand> createConvertToMultiplayerCommand(uint16_t clientId,
                                                                           Protocol&);
    static std::unique_ptr<LobbyCommand> createQuitGameCommand(uint16_t clientId, Protocol&);

public:
    LobbyCommandFactory();
};

#endif
