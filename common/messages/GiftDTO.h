#ifndef GIFT_DTO_H
#define GIFT_DTO_H

#include <cstdint>
#include <string>

enum class GiftResultStatus : uint8_t {
    ACCEPTED,
    REJECTED,
    FAILED,
};

struct GiftOfferDTO {
    uint32_t giftId{0};
    uint16_t senderId{0};
    std::string senderName;
    uint16_t itemId{0};
    uint8_t quantity{0};
    uint8_t quality{0};
};

struct GiftResultDTO {
    uint32_t giftId{0};
    uint16_t senderId{0};
    uint16_t recipientId{0};
    uint16_t itemId{0};
    uint8_t quantity{0};
    uint8_t quality{0};
    GiftResultStatus status{GiftResultStatus::FAILED};
    std::string message;
};

#endif  // GIFT_DTO_H
