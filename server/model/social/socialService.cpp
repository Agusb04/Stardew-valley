#include "server/model/social/socialService.h"

#include <string>
#include <vector>

#include "server/model/entities/player.h"
#include "server/model/items/groundItemService.h"
#include "server/model/map/gameMap.h"
#include "server/model/merchants/npcInteractionService.h"
#include "server/model/players/playerService.h"
namespace {

constexpr float GIFT_INTERACTION_RADIUS = 3.0f;
constexpr uint16_t NPC_SENDER_ID = 0;
constexpr const char* SYSTEM_SENDER_NAME = "Sistema";

}  // namespace

SocialService::SocialService(PlayerService& playerService, ChatService& chat,
                             NpcInteractionService& npcInteractions, GameMap& gameMap,
                             GroundItemService& groundItems, float merchantEnergyCost):
        playerService(playerService),
        chat(chat),
        npcInteractions(npcInteractions),
        gameMap(gameMap),
        groundItems(groundItems),
        merchantEnergyCost(merchantEnergyCost) {}

bool SocialService::interactWithMerchant(uint16_t playerId, PointOfInterest poi) {
    Player* player = playerService.getPlayer(playerId);
    if (player == nullptr || !playerService.isPlayerConnected(playerId)) {
        return false;
    }

    const NpcInteractionResult result = npcInteractions.interact(playerId, *player, gameMap, poi);
    const std::string senderName = result.npcName.empty() ? SYSTEM_SENDER_NAME : result.npcName;
    chat.addPrivate(NPC_SENDER_ID, senderName, playerId, result.message);
    if (result.succeeded()) {
        // Hablar con un comerciante cansa: se cobra al arrancar la conversación.
        player->consumeEnergy(merchantEnergyCost);
    }
    return result.succeeded();
}

bool SocialService::sendNpcChat(uint16_t playerId, const std::string& text) {
    Player* player = playerService.getPlayer(playerId);
    if (player == nullptr || !playerService.isPlayerConnected(playerId)) {
        return false;
    }

    const NpcInteractionResult result =
            npcInteractions.handleCommand(playerId, *player, gameMap, text);
    const std::string senderName = result.npcName.empty() ? SYSTEM_SENDER_NAME : result.npcName;
    chat.addPrivate(NPC_SENDER_ID, senderName, playerId, result.message);
    return result.succeeded();
}

void SocialService::closeNpcChat(uint16_t playerId) { npcInteractions.closeChat(playerId); }

void SocialService::closeOutOfRangeNpcChats() {
    playerService.forEachPlayer([this](uint16_t id, const Player& player) {
        const auto left = npcInteractions.closeIfOutOfRange(id, player, gameMap);
        if (left.has_value() && playerService.isPlayerConnected(id)) {
            chat.addPrivate(NPC_SENDER_ID, left->empty() ? SYSTEM_SENDER_NAME : *left, id,
                            "Te alejaste" + (left->empty() ? std::string() : " de " + *left) +
                                    ". Terminó la conversación.");
        }
    });
}

bool SocialService::sendChat(uint16_t senderId, const std::string& text) {
    const Player* sender = playerService.getPlayer(senderId);
    if (sender == nullptr || !playerService.isPlayerConnected(senderId)) {
        return false;
    }

    if (npcInteractions.hasActiveChat(senderId) && !text.empty() && text.front() == '/') {
        return sendNpcChat(senderId, text);
    }

    const auto parsed = ChatService::parse(text);
    if (!parsed.has_value()) {
        return false;
    }

    if (!parsed->isPrivate) {
        return chat.addBroadcast(senderId, sender->getName(), parsed->body);
    }

    const auto recipientId = playerService.findPlayerByName(parsed->target);
    if (!recipientId.has_value() || !playerService.isPlayerConnected(*recipientId)) {
        return false;
    }

    return chat.addPrivate(senderId, sender->getName(), *recipientId, parsed->body);
}

bool SocialService::sendBroadcastChat(uint16_t senderId, const std::string& text) {
    const Player* sender = playerService.getPlayer(senderId);
    if (sender == nullptr || !playerService.isPlayerConnected(senderId)) {
        return false;
    }
    return chat.addBroadcast(senderId, sender->getName(), text);
}

bool SocialService::sendPrivateChat(uint16_t senderId, const std::string& recipientName,
                                    const std::string& text) {
    const Player* sender = playerService.getPlayer(senderId);
    if (sender == nullptr || !playerService.isPlayerConnected(senderId)) {
        return false;
    }

    const auto recipientId = playerService.findPlayerByName(recipientName);
    if (!recipientId.has_value() || !playerService.isPlayerConnected(*recipientId)) {
        return false;
    }

    return chat.addPrivate(senderId, sender->getName(), *recipientId, text);
}

bool SocialService::offerGift(uint16_t senderId, uint16_t recipientId, uint8_t slot,
                              uint8_t quantity) {
    Player* sender = playerService.getPlayer(senderId);
    if (sender == nullptr || !playerService.isPlayerConnected(senderId)) {
        return false;
    }

    const auto stack = sender->getInventorySlot(slot);
    std::optional<ItemStack> requestedStack;
    const ItemStack* stackPtr = nullptr;
    if (stack.has_value()) {
        stackPtr = &*stack;
        if (quantity > 0 && quantity <= stack->quantity) {
            requestedStack = ItemStack{stack->item, quantity};
            stackPtr = &*requestedStack;
        }
    }

    const Player* recipient = playerService.getPlayer(recipientId);
    if (recipient == nullptr || !playerService.isPlayerConnected(recipientId)) {
        gifts.enqueueOfferFailure(senderId, recipientId, stackPtr,
                                  GiftOfferError::PLAYER_UNAVAILABLE);
        return false;
    }

    if (senderId == recipientId) {
        gifts.enqueueOfferFailure(senderId, recipientId, stackPtr, GiftOfferError::SELF_GIFT);
        return false;
    }

    if (!GameMap::isInInteractionRange(sender->getMapPosition(), recipient->getMapPosition(),
                                       GIFT_INTERACTION_RADIUS)) {
        gifts.enqueueOfferFailure(senderId, recipientId, stackPtr, GiftOfferError::OUT_OF_RANGE);
        return false;
    }

    const bool offered = gifts.offer(*sender, *recipient, slot, quantity);
    drainOrphanedGiftItems();
    return offered;
}

bool SocialService::respondToGift(uint16_t recipientId, uint32_t giftId, bool accept) {
    Player* recipient = playerService.getPlayer(recipientId);
    if (recipient == nullptr || !playerService.isPlayerConnected(recipientId)) {
        return false;
    }

    const auto senderId = gifts.senderOf(giftId);
    if (!senderId.has_value() || !playerService.isPlayerConnected(*senderId)) {
        return false;
    }

    Player* sender = playerService.getPlayer(*senderId);
    if (sender == nullptr) {
        return false;
    }

    const bool responded = gifts.respond(*recipient, *sender, giftId, accept);
    drainOrphanedGiftItems();
    return responded;
}

void SocialService::cancelGiftsFor(uint16_t playerId) {
    gifts.cancelFor(playerId, [this](uint16_t id) { return playerService.getPlayer(id); });
    drainOrphanedGiftItems();
}

void SocialService::remapPlayerId(uint16_t oldId, uint16_t newId) {
    chat.remapPlayerId(oldId, newId);
    gifts.remapPlayerId(oldId, newId);
}

std::vector<PendingChat> SocialService::takePendingChats() { return chat.takePending(); }

std::vector<PendingGiftOffer> SocialService::takePendingGiftOffers() {
    return gifts.takePendingOffers();
}

std::vector<PendingGiftResult> SocialService::takePendingGiftResults() {
    return gifts.takePendingResults();
}

void SocialService::drainOrphanedGiftItems() {
    for (const auto& orphan: gifts.takeOrphanedItems()) {
        const Player* player = playerService.getPlayer(orphan.playerId);
        if (player != nullptr) {
            groundItems.drop(orphan.stack, player->getMapPosition());
        } else {
            groundItems.drop(orphan.stack, gameMap.getPoiPosition(PointOfInterest::PLAYER_BED));
        }
    }
}
