#ifndef MOVE_COMMAND_H
#define MOVE_COMMAND_H
#include <cstdint>

#include "../GameCommand.h"
#include "common/constants/model/Direction.h"
class MoveCommand: public GameCommand {
    Direction direction;
    bool running = false;

public:
    MoveCommand(uint16_t clientId, Direction direction, bool running = false):
            GameCommand(clientId), direction(direction), running(running) {}

    void execute(GameWorld& world) override;
};
#endif
