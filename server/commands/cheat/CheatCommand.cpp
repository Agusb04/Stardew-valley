#include "CheatCommand.h"

#include "server/model/gameWorld.h"

void CheatCommand::execute(GameWorld& world) { world.applyCheat(clientId, code, bundle, amount); }
