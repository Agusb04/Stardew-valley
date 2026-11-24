#include "FaceDirectionCommand.h"

#include "server/model/gameWorld.h"

void FaceDirectionCommand::execute(GameWorld& world) { world.faceDirection(clientId, direction); }
