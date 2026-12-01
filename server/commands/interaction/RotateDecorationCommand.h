#ifndef ROTATE_DECORATION_COMMAND_H
#define ROTATE_DECORATION_COMMAND_H

#include <cstdint>

#include "../GameCommand.h"


class RotateDecorationCommand: public GameCommand {
    uint16_t objectId;

public:
    RotateDecorationCommand(uint16_t clientId, uint16_t objectId):
            GameCommand(clientId), objectId(objectId) {}

    void execute(GameWorld& world) override;
};

#endif  // ROTATE_DECORATION_COMMAND_H
