#ifndef ATTACK_COMMAND_H
#define ATTACK_COMMAND_H
#include "../../constants/model/Tools.h"
#include "../GameCommand.h"
// ejemplo dummy, revisar bien como implementar

class AttackCommand: public GameCommand {
protected:
    uint16_t clientId;
    uint8_t direction;

public:
    AttackCommand(uint16_t clientId, uint8_t direction): clientId(clientId), direction(direction) {}

    void execute(GameWorld& world) override;
};
#endif
