#include "UseToolCommand.h"

#include "server/model/gameWorld.h"

void UseToolCommand::execute(GameWorld& world) { world.useTool(clientId, tool); }
