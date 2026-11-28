#include "RotateDecorationCommand.h"

#include "server/model/gameWorld.h"

void RotateDecorationCommand::execute(GameWorld& world) {
    world.rotateDecoration(clientId, objectId);
}
