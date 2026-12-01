#ifndef SLEEP_COMMAND_H
#define SLEEP_COMMAND_H

#include <cstdint>

#include "server/commands/GameCommand.h"

class SleepCommand: public GameCommand {
public:
    SleepCommand(uint16_t clientId, bool sleeping): GameCommand(clientId), sleeping(sleeping) {}

    void execute(GameWorld& world) override;

private:
    bool sleeping;
};

#endif  // SLEEP_COMMAND_H
