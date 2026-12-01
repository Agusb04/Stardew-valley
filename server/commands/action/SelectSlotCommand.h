#ifndef SELECT_SLOT_COMMAND_H
#define SELECT_SLOT_COMMAND_H

#include <cstdint>

#include "../GameCommand.h"

class SelectSlotCommand: public GameCommand {
    uint8_t slot;

public:
    SelectSlotCommand(uint16_t clientId, uint8_t slot): GameCommand(clientId), slot(slot) {}

    void execute(GameWorld& world) override;
};

#endif  // SELECT_SLOT_COMMAND_H
