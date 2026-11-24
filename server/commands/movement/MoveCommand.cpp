#include "MoveCommand.h"

#include "server/model/gameWorld.h"

void MoveCommand::execute(GameWorld& world) {
    float dx = 0.0f;
    float dy = 0.0f;
    switch (direction) {
        case Direction::UP:
            dy = -1.0f;
            break;
        case Direction::DOWN:
            dy = 1.0f;
            break;
        case Direction::LEFT:
            dx = -1.0f;
            break;
        case Direction::RIGHT:
            dx = 1.0f;
            break;
    }

    world.movePlayerByCommand(clientId, dx, dy, running);
}
