#ifndef DROP_ITEM_COMMAND_H
#define DROP_ITEM_COMMAND_H

#include <cstdint>

#include "../GameCommand.h"

// Tira al suelo, delante del jugador, parte o todo lo que hay en un slot del inventario.
class DropItemCommand: public GameCommand {
    uint8_t slot;
    uint8_t quantity;

public:
    DropItemCommand(uint16_t clientId, uint8_t slot, uint8_t quantity):
            GameCommand(clientId), slot(slot), quantity(quantity) {}

    void execute(GameWorld& world) override;
};

#endif  // DROP_ITEM_COMMAND_H
