#include "DonateMoneyCommand.h"

#include "server/model/gameWorld.h"

void DonateMoneyCommand::execute(GameWorld& world) { world.donateMoney(clientId, amount); }
