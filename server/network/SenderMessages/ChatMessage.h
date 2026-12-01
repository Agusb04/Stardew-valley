#ifndef CHAT_MESSAGE_H
#define CHAT_MESSAGE_H

#include <utility>

#include "OutGoingMessages.h"
#include "common/messages/ChatDTO.h"

class ChatMessage final: public OutGoingMessage {
private:
    ChatDTO chat;

public:
    explicit ChatMessage(ChatDTO chat): chat(std::move(chat)) {}

    void send(ServerProtocol& protocol) const override { protocol.sendChat(chat); }
};

#endif  // CHAT_MESSAGE_H
