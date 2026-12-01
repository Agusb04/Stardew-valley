#ifndef ATTACK_COMMAND_H
#define ATTACK_COMMAND_H
#include <cstdint>

#include "../GameCommand.h"
#include "common/constants/model/Direction.h"

class AttackCommand: public GameCommand {
    Direction direction;

public:
    AttackCommand(uint16_t clientId, Direction direction):
            GameCommand(clientId), direction(direction) {}

    void execute(GameWorld& world) override;
};
#endif
