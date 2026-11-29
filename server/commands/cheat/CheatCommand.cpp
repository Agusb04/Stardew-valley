#include "CheatCommand.h"

#include "server/model/gameWorld.h"

void CheatCommand::execute(GameWorld& world) {
    // La partida decide al crearla si admite cheats: un cliente no puede habilitarlos por su
    // cuenta.
    if (!world.getGameInfo().cheatsEnabled) {
        return;
    }
    world.applyCheat(clientId, code, bundle, amount);
}
