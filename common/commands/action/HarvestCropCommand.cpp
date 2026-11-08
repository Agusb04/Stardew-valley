#include "HarvestCropCommand.h"

#include "server/model/gameWorld.h"

void HarvestCropCommand::execute(GameWorld& world) { world.harvestCrop(clientId); }
