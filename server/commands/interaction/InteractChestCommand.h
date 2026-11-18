#ifndef INTERACT_CHEST_COMMAND_H
#define INTERACT_CHEST_COMMAND_H

#include <cstdint>

#include "../GameCommand.h"

enum class ChestAction : uint8_t { DEPOSIT = 0, WITHDRAW = 1 };

class InteractChestCommand: public GameCommand {
    uint16_t chestId;
    uint8_t playerSlot;
    uint8_t chestSlot;
    uint8_t quantity;
    ChestAction action;

public:
    InteractChestCommand(uint16_t clientId, uint16_t chestId, uint8_t playerSlot, uint8_t chestSlot,
                         uint8_t quantity, ChestAction action):
            GameCommand(clientId),
            chestId(chestId),
            playerSlot(playerSlot),
            chestSlot(chestSlot),
            quantity(quantity),
            action(action) {}

    void execute(GameWorld& world) override;
};

#endif  // INTERACT_CHEST_COMMAND_H
