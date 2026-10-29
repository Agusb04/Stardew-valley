#include "GameCommandFactory.h"

#include <memory>

#include "movement/MoveCommand.h"

GameCommandFactory::GameCommandFactory() {
    commands[GameOperation::MOVE] = &GameCommandFactory::createMoveCommand;
}

std::unique_ptr<GameCommand> GameCommandFactory::createMoveCommand(uint16_t clientId,
                                                                   Protocol& protocol) {
    uint8_t direction = protocol.receiveByte();
    return std::make_unique<MoveCommand>(clientId, static_cast<Direction>(direction));
}
