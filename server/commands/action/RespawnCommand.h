#ifndef RESPAWN_COMMAND_H
#define RESPAWN_COMMAND_H
#pragma once

#include "../GameCommand.h"


class RespawnCommand: public GameCommand {
public:
    explicit RespawnCommand(uint16_t clientId): GameCommand(clientId) {}

    void execute(GameWorld& world) override;
};

#endif  // RESPAWN_COMMAND_H
