#ifndef DONATE_MONEY_COMMAND_H
#define DONATE_MONEY_COMMAND_H

#include <cstdint>

#include "server/commands/GameCommand.h"

class DonateMoneyCommand: public GameCommand {
private:
    uint32_t amount;

public:
    DonateMoneyCommand(uint16_t clientId, uint32_t amount): GameCommand(clientId), amount(amount) {}

    void execute(GameWorld& world) override;
};

#endif  // DONATE_MONEY_COMMAND_H
