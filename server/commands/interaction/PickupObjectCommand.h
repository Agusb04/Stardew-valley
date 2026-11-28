#ifndef PICKUP_OBJECT_COMMAND_H
#define PICKUP_OBJECT_COMMAND_H

#include <cstdint>

#include "../GameCommand.h"

// Devuelve un mueble o un cofre vacío al inventario del jugador.
class PickupObjectCommand: public GameCommand {
    uint16_t objectId;
    uint8_t objectType;

public:
    PickupObjectCommand(uint16_t clientId, uint16_t objectId, uint8_t objectType):
            GameCommand(clientId), objectId(objectId), objectType(objectType) {}

    void execute(GameWorld& world) override;
};

#endif  // PICKUP_OBJECT_COMMAND_H
