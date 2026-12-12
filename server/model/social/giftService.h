#ifndef GIFT_SERVICE_H
#define GIFT_SERVICE_H

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "common/messages/GiftDTO.h"
#include "server/model/entities/player.h"

struct PendingGiftOffer {
    uint16_t targetId{};
    GiftOfferDTO offer;
};

struct PendingGiftResult {
    uint16_t targetId{};
    GiftResultDTO result;
};

struct OrphanedGiftItem {
    uint16_t playerId{};
    ItemStack stack;
};

enum class GiftOfferError : uint8_t {
    NONE,
    SELF_GIFT,
    INVALID_ITEM,
    INVALID_QUANTITY,
    NOT_GIFTABLE,
    RECIPIENT_FULL,
    OUT_OF_RANGE,
    PLAYER_UNAVAILABLE,
    INTERNAL_ERROR,
};

class GiftService {
public:
    using PlayerLookup = std::function<Player*(uint16_t)>;

    bool offer(Player& sender, const Player& recipient, uint8_t slot, uint8_t quantity);
    bool respond(Player& recipient, Player& sender, uint32_t giftId, bool accept);
    void cancelFor(uint16_t playerId, const PlayerLookup& lookup);
    void remapPlayerId(uint16_t oldId, uint16_t newId);
    void enqueueOfferFailure(uint16_t senderId, uint16_t recipientId, const ItemStack* stack,
                             GiftOfferError error);

    std::optional<uint16_t> senderOf(uint32_t giftId) const;

    std::vector<PendingGiftOffer> takePendingOffers();
    std::vector<PendingGiftResult> takePendingResults();
    std::vector<OrphanedGiftItem> takeOrphanedItems();

private:
    struct PendingGift {
        uint32_t id{};
        uint16_t senderId{};
        uint16_t recipientId{};
        ItemStack stack;
    };

    std::unordered_map<uint32_t, PendingGift> pending;
    std::vector<PendingGiftOffer> pendingOffers;
    std::vector<PendingGiftResult> pendingResults;
    std::vector<OrphanedGiftItem> orphanedItems;
    uint32_t nextGiftId{1};

    static bool isGiftable(const Item& item);
    void returnToSender(Player& sender, const ItemStack& stack);
    void removePendingOffer(uint32_t giftId);
    void enqueueResult(const PendingGift& gift, GiftResultStatus status,
                       const std::string& message);
};

#endif  // GIFT_SERVICE_H
