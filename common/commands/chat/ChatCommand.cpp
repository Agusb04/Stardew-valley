#include "ChatCommand.h"

#include "server/model/gameWorld.h"

void ChatCommand::execute(GameWorld& world) {
    switch (mode) {
        case ChatMode::AUTO:
            world.sendChat(clientId, text);
            break;
        case ChatMode::BROADCAST:
            world.sendBroadcastChat(clientId, text);
            break;
        case ChatMode::PRIVATE:
            world.sendPrivateChat(clientId, recipientName, text);
            break;
    }
}
