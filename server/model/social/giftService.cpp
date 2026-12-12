#include "server/model/social/giftService.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include "common/constants/model/ItemType.h"

namespace {

std::string offerErrorMessage(GiftOfferError error) {
    switch (error) {
        case GiftOfferError::SELF_GIFT:
            return "No podés regalarte a vos mismo";
        case GiftOfferError::INVALID_ITEM:
            return "Ítem inválido";
        case GiftOfferError::INVALID_QUANTITY:
            return "Cantidad inválida";
        case GiftOfferError::NOT_GIFTABLE:
            return "Ese ítem no se puede regalar";
        case GiftOfferError::RECIPIENT_FULL:
            return "El inventario del destinatario está lleno";
        case GiftOfferError::OUT_OF_RANGE:
            return "El jugador está demasiado lejos";
        case GiftOfferError::PLAYER_UNAVAILABLE:
            return "Jugador no disponible";
        case GiftOfferError::INTERNAL_ERROR:
            return "No se pudo completar la operación";
        case GiftOfferError::NONE:
            return "";
    }
    return "";
}

}  // namespace

bool GiftService::isGiftable(const Item& item) {
    if (item.isTool || item.type == ItemType::BED) {
        return false;
    }
    return Player::isItemTradable(item.id);
}

bool GiftService::offer(Player& sender, const Player& recipient, uint8_t slot, uint8_t quantity) {
    if (slot >= INVENTORY_CAPACITY) {
        enqueueOfferFailure(sender.getId(), recipient.getId(), nullptr,
                            GiftOfferError::INVALID_ITEM);
        return false;
    }

    const auto stack = sender.getInventorySlot(slot);
    if (!stack.has_value()) {
        enqueueOfferFailure(sender.getId(), recipient.getId(), nullptr,
                            GiftOfferError::INVALID_ITEM);
        return false;
    }

    if (quantity == 0 || quantity > stack->quantity) {
        enqueueOfferFailure(sender.getId(), recipient.getId(), &*stack,
                            GiftOfferError::INVALID_QUANTITY);
        return false;
    }

    const ItemStack giftStack{stack->item, quantity};
    if (&sender == &recipient) {
        enqueueOfferFailure(sender.getId(), recipient.getId(), &giftStack,
                            GiftOfferError::SELF_GIFT);
        return false;
    }

    if (!isGiftable(giftStack.item)) {
        enqueueOfferFailure(sender.getId(), recipient.getId(), &giftStack,
                            GiftOfferError::NOT_GIFTABLE);
        return false;
    }

    if (!recipient.canAddItem(giftStack)) {
        enqueueOfferFailure(sender.getId(), recipient.getId(), &giftStack,
                            GiftOfferError::RECIPIENT_FULL);
        return false;
    }

    if (!sender.removeItem(slot, quantity)) {
        enqueueOfferFailure(sender.getId(), recipient.getId(), &giftStack,
                            GiftOfferError::INTERNAL_ERROR);
        return false;
    }

    const PendingGift gift{nextGiftId++, sender.getId(), recipient.getId(), giftStack};
    pending.emplace(gift.id, gift);

    GiftOfferDTO offer;
    offer.giftId = gift.id;
    offer.senderId = sender.getId();
    offer.senderName = sender.getName();
    offer.itemId = giftStack.item.id;
    offer.quantity = giftStack.quantity;
    offer.quality = static_cast<uint8_t>(giftStack.item.quality);
    pendingOffers.push_back(PendingGiftOffer{recipient.getId(), std::move(offer)});

    return true;
}

bool GiftService::respond(Player& recipient, Player& sender, uint32_t giftId, bool accept) {
    auto it = pending.find(giftId);
    if (it == pending.end() || it->second.senderId != sender.getId() ||
        it->second.recipientId != recipient.getId()) {
        return false;
    }

    const PendingGift gift = it->second;
    pending.erase(it);
    removePendingOffer(gift.id);

    if (!accept) {
        returnToSender(sender, gift.stack);
        enqueueResult(gift, GiftResultStatus::REJECTED, "Regalo rechazado");
        return true;
    }

    if (recipient.addItem(gift.stack)) {
        enqueueResult(gift, GiftResultStatus::ACCEPTED, "Regalo aceptado");
        return true;
    }

    returnToSender(sender, gift.stack);
    enqueueResult(gift, GiftResultStatus::FAILED, "No se pudo entregar el regalo");
    return true;
}

void GiftService::cancelFor(uint16_t playerId, const PlayerLookup& lookup) {
    for (auto it = pending.begin(); it != pending.end();) {
        if (it->second.senderId != playerId && it->second.recipientId != playerId) {
            ++it;
            continue;
        }

        const PendingGift gift = it->second;
        it = pending.erase(it);
        removePendingOffer(gift.id);

        Player* sender = lookup(gift.senderId);
        if (sender != nullptr) {
            returnToSender(*sender, gift.stack);
        } else {
            orphanedItems.push_back(OrphanedGiftItem{gift.senderId, gift.stack});
        }

        enqueueResult(gift, GiftResultStatus::FAILED, "Regalo cancelado");
    }
}

void GiftService::remapPlayerId(uint16_t oldId, uint16_t newId) {
    if (oldId == newId)
        return;

    for (auto& entry: pending) {
        auto& gift = entry.second;
        if (gift.senderId == oldId) {
            gift.senderId = newId;
        }
        if (gift.recipientId == oldId) {
            gift.recipientId = newId;
        }
    }
    for (auto& pendingOffer: pendingOffers) {
        if (pendingOffer.targetId == oldId) {
            pendingOffer.targetId = newId;
        }
        if (pendingOffer.offer.senderId == oldId) {
            pendingOffer.offer.senderId = newId;
        }
    }
    for (auto& result: pendingResults) {
        if (result.targetId == oldId) {
            result.targetId = newId;
        }
        if (result.result.senderId == oldId) {
            result.result.senderId = newId;
        }
        if (result.result.recipientId == oldId) {
            result.result.recipientId = newId;
        }
    }
    for (auto& item: orphanedItems) {
        if (item.playerId == oldId) {
            item.playerId = newId;
        }
    }
}

std::optional<uint16_t> GiftService::senderOf(uint32_t giftId) const {
    auto it = pending.find(giftId);
    if (it == pending.end()) {
        return std::nullopt;
    }
    return it->second.senderId;
}

std::vector<PendingGiftOffer> GiftService::takePendingOffers() {
    std::vector<PendingGiftOffer> offers;
    offers.swap(pendingOffers);
    return offers;
}

std::vector<PendingGiftResult> GiftService::takePendingResults() {
    std::vector<PendingGiftResult> results;
    results.swap(pendingResults);
    return results;
}

std::vector<OrphanedGiftItem> GiftService::takeOrphanedItems() {
    std::vector<OrphanedGiftItem> items;
    items.swap(orphanedItems);
    return items;
}

void GiftService::enqueueOfferFailure(uint16_t senderId, uint16_t recipientId,
                                      const ItemStack* stack, GiftOfferError error) {
    if (error == GiftOfferError::NONE) {
        return;
    }

    GiftResultDTO result;
    result.senderId = senderId;
    result.recipientId = recipientId;
    if (stack != nullptr) {
        result.itemId = stack->item.id;
        result.quantity = stack->quantity;
        result.quality = static_cast<uint8_t>(stack->item.quality);
    }
    result.status = GiftResultStatus::FAILED;
    result.message = offerErrorMessage(error);

    pendingResults.push_back(PendingGiftResult{senderId, std::move(result)});
}

void GiftService::returnToSender(Player& sender, const ItemStack& stack) {
    if (!sender.addItem(stack)) {
        orphanedItems.push_back(OrphanedGiftItem{sender.getId(), stack});
    }
}

void GiftService::removePendingOffer(uint32_t giftId) {
    pendingOffers.erase(std::remove_if(pendingOffers.begin(), pendingOffers.end(),
                                       [giftId](const PendingGiftOffer& offer) {
                                           return offer.offer.giftId == giftId;
                                       }),
                        pendingOffers.end());
}

void GiftService::enqueueResult(const PendingGift& gift, GiftResultStatus status,
                                const std::string& message) {
    GiftResultDTO result;
    result.giftId = gift.id;
    result.senderId = gift.senderId;
    result.recipientId = gift.recipientId;
    result.itemId = gift.stack.item.id;
    result.quantity = gift.stack.quantity;
    result.quality = static_cast<uint8_t>(gift.stack.item.quality);
    result.status = status;
    result.message = message;

    pendingResults.push_back(PendingGiftResult{gift.senderId, result});
    pendingResults.push_back(PendingGiftResult{gift.recipientId, result});
}
