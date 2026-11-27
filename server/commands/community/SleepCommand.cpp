#include "SleepCommand.h"

#include "server/model/gameWorld.h"

void SleepCommand::execute(GameWorld& world) { world.setSleeping(clientId, sleeping); }
