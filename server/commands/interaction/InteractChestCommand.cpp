#include "InteractChestCommand.h"

#include "server/model/gameWorld.h"

void InteractChestCommand::execute(GameWorld& world) {
    world.interactWithChest(clientId, chestId, playerSlot, chestSlot, quantity,
                            action == ChestAction::DEPOSIT);
}
