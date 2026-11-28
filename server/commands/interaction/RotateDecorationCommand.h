#ifndef ROTATE_DECORATION_COMMAND_H
#define ROTATE_DECORATION_COMMAND_H

#include <cstdint>

#include "../GameCommand.h"

// Gira (espeja) un mueble ya colocado. El servidor toma la zona del jugador, no la del cliente.
class RotateDecorationCommand: public GameCommand {
    uint16_t objectId;

public:
    RotateDecorationCommand(uint16_t clientId, uint16_t objectId):
            GameCommand(clientId), objectId(objectId) {}

    void execute(GameWorld& world) override;
};

#endif  // ROTATE_DECORATION_COMMAND_H
