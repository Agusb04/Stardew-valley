#include "DonateBundleItemCommand.h"

#include "server/model/gameWorld.h"

void DonateBundleItemCommand::execute(GameWorld& world) {
    world.donateBundleItem(clientId, bundle, slot, quantity);
}
