#ifndef GIVE_GIFT_COMMAND_H
#define GIVE_GIFT_COMMAND_H

#include <cstdint>

#include "../GameCommand.h"

class GiveGiftCommand: public GameCommand {
    uint16_t recipientId;
    uint8_t slot;
    uint8_t quantity;

public:
    GiveGiftCommand(uint16_t clientId, uint16_t recipientId, uint8_t slot, uint8_t quantity):
            GameCommand(clientId), recipientId(recipientId), slot(slot), quantity(quantity) {}

    void execute(GameWorld& world) override;
};

#endif  // GIVE_GIFT_COMMAND_H
