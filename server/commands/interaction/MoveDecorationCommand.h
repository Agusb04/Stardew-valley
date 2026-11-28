#ifndef MOVE_DECORATION_COMMAND_H
#define MOVE_DECORATION_COMMAND_H

#include <cstdint>

#include "../GameCommand.h"

// Mueve un mueble ya colocado. El servidor toma la zona del jugador, no la del cliente.
class MoveDecorationCommand: public GameCommand {
    uint16_t objectId;
    uint8_t objectType;
    uint32_t x;
    uint32_t y;

public:
    MoveDecorationCommand(uint16_t clientId, uint16_t objectId, uint8_t objectType, uint32_t x,
                          uint32_t y):
            GameCommand(clientId), objectId(objectId), objectType(objectType), x(x), y(y) {}

    void execute(GameWorld& world) override;
};

#endif  // MOVE_DECORATION_COMMAND_H
