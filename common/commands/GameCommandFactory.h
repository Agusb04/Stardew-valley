#ifndef COMMAND_FACTORY_H
#define COMMAND_FACTORY_H
#include <memory>

#include "common/GameOperation.h"
#include "common/commands/CommandFactoryBase.h"
#include "common/commands/GameCommand.h"

class GameCommandFactory: public CommandFactoryBase<GameCommand, GameOperation> {
    static std::unique_ptr<GameCommand> createMoveCommand(uint16_t clientId, Protocol& protocol);

public:
    GameCommandFactory();
};

#endif
