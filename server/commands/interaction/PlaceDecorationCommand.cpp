#include "PlaceDecorationCommand.h"

#include "server/model/gameWorld.h"

void PlaceDecorationCommand::execute(GameWorld& world) {
    world.placeDecoration(clientId, slot, Position{static_cast<float>(x), static_cast<float>(y)});
}
