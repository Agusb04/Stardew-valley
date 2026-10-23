#ifndef COMMAND_FACTORY_H
#define COMMAND_FACTORY_H
#include "../GameOperation.h"

#include "CommandFactoryBase.h"
#include "GameCommand.h"

class GameCommandFactory: public CommandFactoryBase<GameCommand, GameOperation> {
    static std::unique_ptr<GameCommand> createMoveCommand(uint16_t clientId, Protocol& protocol);

public:
    GameCommandFactory();
};

#endif
