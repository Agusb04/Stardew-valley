#ifndef ATTACK_COMMAND_H
#define ATTACK_COMMAND_H
#include <cstdint>

#include "../../constants/model/Direction.h"
#include "../GameCommand.h"

class AttackCommand: public GameCommand {
    Direction direction;

public:
    AttackCommand(uint16_t clientId, Direction direction):
            GameCommand(clientId), direction(direction) {}

    void execute(GameWorld& world) override;
};
#endif
