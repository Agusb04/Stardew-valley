#include "CollectAnimalProductCommand.h"

#include "server/model/gameWorld.h"

void CollectAnimalProductCommand::execute(GameWorld& world) {
    world.collectAnimalProduct(clientId);
}
