#include "GiveGiftCommand.h"

#include "server/model/gameWorld.h"

void GiveGiftCommand::execute(GameWorld& world) {
    world.offerGift(clientId, recipientId, slot, quantity);
}
