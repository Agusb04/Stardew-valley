#ifndef FACE_DIRECTION_COMMAND_H
#define FACE_DIRECTION_COMMAND_H

#include <cstdint>

#include "../GameCommand.h"
#include "common/constants/model/Direction.h"

class FaceDirectionCommand: public GameCommand {
    Direction direction;

public:
    FaceDirectionCommand(uint16_t clientId, Direction direction):
            GameCommand(clientId), direction(direction) {}

    void execute(GameWorld& world) override;
};

#endif  // FACE_DIRECTION_COMMAND_H
