#ifndef CHAT_MESSAGE_H
#define CHAT_MESSAGE_H

#include <cstdint>
#include <string>
#include <utility>

#include "OutGoingMessages.h"
#include "common/constants/ServerMessages/ServerMessageType.h"

class ChatMessage final: public OutGoingMessage {
private:
    std::string senderName;
    std::string text;

public:
    ChatMessage(std::string _senderName, std::string text):
            senderName(std::move(_senderName)), text(std::move(text)) {}

    void send(ServerProtocol& protocol) const override {
        protocol.sendByte(static_cast<uint8_t>(ServerMessageType::CHAT));
        protocol.sendString(senderName);
        protocol.sendString(text);
    }
};

#endif
