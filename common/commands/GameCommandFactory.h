#ifndef COMMAND_FACTORY_H
#define COMMAND_FACTORY_H
#include "CommandFactoryBase.h"
#include "GameCommand.h"
#include "GameOperation.h"

class GameCommandFactory: public CommandFactoryBase<GameCommand, GameOperation> {
    static std::unique_ptr<GameCommand> createMoveCommand(uint16_t clientId, Protocol& protocol);

public:
    GameCommandFactory();
};

#endif
