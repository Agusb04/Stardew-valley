#include "MoveCommand.h"

#include "server/model/entities/player.h"
#include "server/model/gameWorld.h"

void MoveCommand::execute(GameWorld& world) {
    Player* player = world.getPlayer(clientId);
    if (player == nullptr) {
        return;
    }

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

    player->move(dx, dy, 1.0f);
}
