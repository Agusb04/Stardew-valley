#ifndef USE_TOOL_COMMAND_H
#define USE_TOOL_COMMAND_H
#include <cstdint>

#include "../../constants/model/Tools.h"
#include "../GameCommand.h"

class UseToolCommand: public GameCommand {
    Tools tool;

public:
    UseToolCommand(uint16_t clientId, Tools tool): GameCommand(clientId), tool(tool) {}

    void execute(GameWorld& world) override;
};
#endif
