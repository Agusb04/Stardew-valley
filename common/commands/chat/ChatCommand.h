#ifndef CHAT_COMMAND_H
#define CHAT_COMMAND_H

#include <cstdint>
#include <string>
#include <utility>

#include "../GameCommand.h"

enum class ChatMode : uint8_t {
    AUTO,
    BROADCAST,
    PRIVATE,
};

class ChatCommand: public GameCommand {
    ChatMode mode;
    std::string text;
    std::string recipientName;

public:
    ChatCommand(uint16_t clientId, ChatMode mode, std::string text, std::string recipientName = {}):
            GameCommand(clientId),
            mode(mode),
            text(std::move(text)),
            recipientName(std::move(recipientName)) {}

    void execute(GameWorld& world) override;
};

#endif  // CHAT_COMMAND_H
