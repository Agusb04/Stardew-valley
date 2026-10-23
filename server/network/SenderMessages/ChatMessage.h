#ifndef CHAT_MESSAGE_H
#define CHAT_MESSAGE_H

#include <cstdint>
#include <string>
#include <utility>

#include "common/constants/ServerMessageType.h"

#include "OutgoingMessage.h"

class ChatMessage final: public OutgoingMessage {
private:
    std::string sender_name;
    std::string text;

public:
    ChatMessage(std::string sender_name, std::string text):
            sender_name(std::move(sender_name)), text(std::move(text)) {}

    void send(ServerProtocol& protocol) const override {
        protocol.send_byte(static_cast<uint8_t>(ServerMessageType::CHAT));
        protocol.send_string(sender_name);
        protocol.send_string(text);
    }
};

#endif