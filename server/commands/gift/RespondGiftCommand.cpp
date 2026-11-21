#include "RespondGiftCommand.h"

#include "server/model/gameWorld.h"

void RespondGiftCommand::execute(GameWorld& world) {
    world.respondToGift(clientId, giftId, accept);
}
