#ifndef USE_TOOL_COMMAND_H
#define USE_TOOL_COMMAND_H
#include <cstdint>

#include "../GameCommand.h"
#include "common/constants/model/Tools.h"

class UseToolCommand: public GameCommand {
    Tools tool;

public:
    UseToolCommand(uint16_t clientId, Tools tool): GameCommand(clientId), tool(tool) {}

    void execute(GameWorld& world) override;
};
#endif
