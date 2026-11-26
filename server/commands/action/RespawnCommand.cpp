#include "RespawnCommand.h"

#include "server/model/gameWorld.h"

void RespawnCommand::execute(GameWorld& world) { world.respawnPlayer(clientId); }
