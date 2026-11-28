#include "PickupObjectCommand.h"

#include "server/model/gameWorld.h"

void PickupObjectCommand::execute(GameWorld& world) {
    world.pickupObject(clientId, objectId, objectType);
}
