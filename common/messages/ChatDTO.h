#ifndef CHAT_DTO_H
#define CHAT_DTO_H

#include <cstdint>
#include <string>

struct ChatDTO {
    uint16_t senderId{0};
    std::string senderName;
    std::string text;
    bool isPrivate{false};
};

#endif  // CHAT_DTO_H
