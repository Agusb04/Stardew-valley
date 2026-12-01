#ifndef INTERACT_NPC_COMMAND_H
#define INTERACT_NPC_COMMAND_H
#include <cstdint>

#include "../GameCommand.h"
#include "common/constants/model/PointOfInterest.h"

class InteractNpcCommand: public GameCommand {
    PointOfInterest poi;

public:
    InteractNpcCommand(uint16_t clientId, PointOfInterest target):
            GameCommand(clientId), poi(target) {}

    void execute(GameWorld& world) override;
};
#endif  // INTERACT_NPC_COMMAND_H
