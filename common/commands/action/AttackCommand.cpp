#include "AttackCommand.h"

#include "server/model/gameWorld.h"

void AttackCommand::execute(GameWorld& world) { world.attack(clientId, direction); }
