#ifndef CHEAT_COMMAND_H
#define CHEAT_COMMAND_H

#include <cstdint>

#include "../GameCommand.h"
#include "common/constants/model/CheatCode.h"

class CheatCommand: public GameCommand {
    CheatCode code;
    uint8_t bundle;
    int32_t amount;

public:
    CheatCommand(uint16_t clientId, CheatCode code, uint8_t bundle, int32_t amount):
            GameCommand(clientId), code(code), bundle(bundle), amount(amount) {}

    void execute(GameWorld& world) override;
};

#endif  // CHEAT_COMMAND_H
