#include "DropItemCommand.h"

#include "server/model/gameWorld.h"

void DropItemCommand::execute(GameWorld& world) { world.dropItem(clientId, slot, quantity); }
