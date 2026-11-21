#ifndef RESPOND_GIFT_COMMAND_H
#define RESPOND_GIFT_COMMAND_H

#include <cstdint>

#include "../GameCommand.h"

class RespondGiftCommand: public GameCommand {
    uint32_t giftId;
    bool accept;

public:
    RespondGiftCommand(uint16_t clientId, uint32_t giftId, bool accept):
            GameCommand(clientId), giftId(giftId), accept(accept) {}

    void execute(GameWorld& world) override;
};

#endif  // RESPOND_GIFT_COMMAND_H
