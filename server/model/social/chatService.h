#ifndef CHAT_SERVICE_H
#define CHAT_SERVICE_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "common/messages/ChatDTO.h"

struct PendingChat {
    ChatDTO dto;
    std::optional<uint16_t> recipientId;
};

class ChatService {
public:
    static constexpr std::size_t MAX_MESSAGE_LENGTH = 200;

    struct ParsedMessage {
        bool isPrivate{false};
        std::string target;
        std::string body;
    };

    static std::optional<ParsedMessage> parse(const std::string& text);

    bool addBroadcast(uint16_t senderId, const std::string& senderName, const std::string& text);
    bool addPrivate(uint16_t senderId, const std::string& senderName, uint16_t recipientId,
                    const std::string& text);

    std::vector<PendingChat> takePending();
    void remapPlayerId(uint16_t oldId, uint16_t newId);

private:
    std::vector<PendingChat> pending;

    static bool normalize(std::string& text);
};

#endif  // CHAT_SERVICE_H
