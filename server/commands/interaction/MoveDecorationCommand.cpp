#include "MoveDecorationCommand.h"

#include "server/model/gameWorld.h"

void MoveDecorationCommand::execute(GameWorld& world) {
    world.moveDecoration(clientId, objectId, objectType,
                         Position{static_cast<float>(x), static_cast<float>(y)});
}
