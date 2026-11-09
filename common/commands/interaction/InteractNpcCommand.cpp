#include "InteractNpcCommand.h"

#include "server/model/gameWorld.h"

void InteractNpcCommand::execute(GameWorld& world) { world.interactWithNpc(clientId, poi); }
