#ifndef ACCEPT_END_DAY_COMMAND_H
#define ACCEPT_END_DAY_COMMAND_H

#include <cstdint>

#include "server/commands/GameCommand.h"

class AcceptEndDayCommand: public GameCommand {
public:
    explicit AcceptEndDayCommand(uint16_t clientId): GameCommand(clientId) {}

    void execute(GameWorld& world) override;
};

#endif  // ACCEPT_END_DAY_COMMAND_H
