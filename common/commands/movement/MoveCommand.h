#ifndef MOVE_COMMAND_H
#define MOVE_COMMAND_H
#include <cstdint>

#include "../../constants/model/Direction.h"
#include "../GameCommand.h"
class MoveCommand: public GameCommand {
    Direction direction;

public:
    MoveCommand(uint16_t clientId, Direction direction):
            GameCommand(clientId), direction(direction) {}

    void execute(GameWorld& world) override;
};
#endif
