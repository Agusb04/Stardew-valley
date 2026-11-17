#ifndef PLACE_DECORATION_COMMAND_H
#define PLACE_DECORATION_COMMAND_H

#include <cstdint>

#include "../GameCommand.h"

class PlaceDecorationCommand: public GameCommand {
    uint8_t slot;
    uint32_t x;
    uint32_t y;

public:
    PlaceDecorationCommand(uint16_t clientId, uint8_t slot, uint32_t x, uint32_t y):
            GameCommand(clientId), slot(slot), x(x), y(y) {}

    void execute(GameWorld& world) override;
};

#endif  // PLACE_DECORATION_COMMAND_H
