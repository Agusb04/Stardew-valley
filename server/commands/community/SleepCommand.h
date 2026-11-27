#ifndef SLEEP_COMMAND_H
#define SLEEP_COMMAND_H

#include <cstdint>

#include "server/commands/GameCommand.h"

// Acostarse en la cama (o levantarse). Cuando todos los conectados están acostados termina el día.
class SleepCommand: public GameCommand {
public:
    SleepCommand(uint16_t clientId, bool sleeping): GameCommand(clientId), sleeping(sleeping) {}

    void execute(GameWorld& world) override;

private:
    bool sleeping;
};

#endif  // SLEEP_COMMAND_H
