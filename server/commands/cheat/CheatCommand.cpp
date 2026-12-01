#include "CheatCommand.h"

#include "server/model/gameWorld.h"

void CheatCommand::execute(GameWorld& world) {
    if (!world.getGameInfo().cheatsEnabled) {
        return;
    }
    world.applyCheat(clientId, code, bundle, amount);
}
