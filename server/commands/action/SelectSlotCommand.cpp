#include "SelectSlotCommand.h"

#include "server/model/gameWorld.h"

void SelectSlotCommand::execute(GameWorld& world) { world.selectSlot(clientId, slot); }
