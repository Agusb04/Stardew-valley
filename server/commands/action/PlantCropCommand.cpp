#include "PlantCropCommand.h"

#include "server/model/gameWorld.h"

void PlantCropCommand::execute(GameWorld& world) { world.plantCrop(clientId, species); }
