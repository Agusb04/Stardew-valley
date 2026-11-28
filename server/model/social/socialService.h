#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "common/constants/model/PointOfInterest.h"
#include "server/model/social/chatService.h"
#include "server/model/social/giftService.h"

class GameMap;
class GroundItemService;
class NpcInteractionService;
class PlayerService;

class SocialService {
public:
    SocialService(PlayerService& playerService, ChatService& chat,
                  NpcInteractionService& npcInteractions, GameMap& gameMap,
                  GroundItemService& groundItems, float merchantEnergyCost = 0.0F);

    bool interactWithMerchant(uint16_t playerId, PointOfInterest poi);
    bool sendNpcChat(uint16_t playerId, const std::string& text);
    void closeNpcChat(uint16_t playerId);
    // Termina las conversaciones con comerciantes de quienes ya se alejaron de ellos.
    void closeOutOfRangeNpcChats();

    bool sendChat(uint16_t senderId, const std::string& text);
    bool sendBroadcastChat(uint16_t senderId, const std::string& text);
    bool sendPrivateChat(uint16_t senderId, const std::string& recipientName,
                         const std::string& text);

    bool offerGift(uint16_t senderId, uint16_t recipientId, uint8_t slot, uint8_t quantity);
    bool respondToGift(uint16_t recipientId, uint32_t giftId, bool accept);
    void cancelGiftsFor(uint16_t playerId);
    void remapPlayerId(uint16_t oldId, uint16_t newId);

    std::vector<PendingChat> takePendingChats();
    std::vector<PendingGiftOffer> takePendingGiftOffers();
    std::vector<PendingGiftResult> takePendingGiftResults();

private:
    PlayerService& playerService;
    ChatService& chat;
    GiftService gifts;
    NpcInteractionService& npcInteractions;
    GameMap& gameMap;
    GroundItemService& groundItems;
    // Energía que cuesta empezar a hablar con un comerciante.
    float merchantEnergyCost;

    void drainOrphanedGiftItems();
};
