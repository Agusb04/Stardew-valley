#include "server/model/merchants/merchantManager.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include "common/items/ItemCatalog.h"
#include "common/items/ItemDefinition.h"
#include "server/model/entities/inventory.h"
#include "server/model/entities/item.h"
#include "server/model/items/itemFactory.h"

namespace {

TradeResult failure(TradeStatus status, std::optional<ItemId> itemId = std::nullopt,
                    uint32_t quantity = 0) {
    return TradeResult{status, itemId, quantity, 0, 0};
}

std::optional<uint32_t> checkedTotal(uint32_t unitPrice, uint32_t quantity) {
    const uint64_t total = static_cast<uint64_t>(unitPrice) * quantity;
    if (total > std::numeric_limits<uint32_t>::max()) {
        return std::nullopt;
    }
    return static_cast<uint32_t>(total);
}

bool sameItem(const Item& left, const Item& right) {
    return left.id == right.id && left.quality == right.quality;
}

uint32_t availableInventorySpace(const Player& player, const Item& item) {
    uint32_t available = 0;
    for (uint8_t slotIndex = 0; slotIndex < INVENTORY_CAPACITY; ++slotIndex) {
        const auto slot = player.getInventorySlot(slotIndex);
        if (!slot.has_value()) {
            available += ItemStack::MAX_STACK;
            continue;
        }
        if (sameItem(slot->item, item) && !slot->item.isTool) {
            available += ItemStack::MAX_STACK - slot->quantity;
        }
    }
    return available;
}

uint32_t matchingQuantity(const Player& player, const Item& item) {
    uint32_t total = 0;
    for (uint8_t slotIndex = 0; slotIndex < INVENTORY_CAPACITY; ++slotIndex) {
        const auto slot = player.getInventorySlot(slotIndex);
        if (slot.has_value() && sameItem(slot->item, item)) {
            total += slot->quantity;
        }
    }
    return total;
}

bool addQuantity(Player& player, const Item& item, uint32_t quantity) {
    uint32_t remaining = quantity;
    while (remaining > 0) {
        const uint8_t chunk = static_cast<uint8_t>(
                std::min<uint32_t>(remaining, static_cast<uint32_t>(ItemStack::MAX_STACK)));
        if (!player.addItem(ItemStack{item, chunk})) {
            return false;
        }
        remaining -= chunk;
    }
    return true;
}

bool removeQuantity(Player& player, const Item& item, uint32_t quantity) {
    uint32_t remaining = quantity;
    for (uint8_t slotIndex = 0; slotIndex < INVENTORY_CAPACITY && remaining > 0; ++slotIndex) {
        const auto slot = player.getInventorySlot(slotIndex);
        if (!slot.has_value() || !sameItem(slot->item, item)) {
            continue;
        }

        const uint8_t toRemove = static_cast<uint8_t>(
                std::min<uint32_t>(remaining, static_cast<uint32_t>(slot->quantity)));
        if (!player.removeItem(slotIndex, toRemove)) {
            return false;
        }
        remaining -= toRemove;
    }
    return remaining == 0;
}

TradeStatus validateTradable(ItemId itemId) {
    const ItemDefinition* definition = ItemCatalog::getInstance().getDefinition(itemId);
    if (definition == nullptr) {
        return TradeStatus::UNKNOWN_ITEM;
    }
    if (!definition->isTradable) {
        return TradeStatus::PROTECTED_ITEM;
    }
    return TradeStatus::SUCCESS;
}

}  // namespace

TradeResult MerchantManager::buy(Player& player, const Merchant& merchant,
                                 const std::string& productKey, uint32_t quantity) const {
    if (quantity == 0) {
        return failure(TradeStatus::INVALID_QUANTITY);
    }

    const auto offer = merchant.findOffer(productKey);
    if (!offer.has_value()) {
        return failure(TradeStatus::UNKNOWN_PRODUCT);
    }
    if (!offer->availableForPurchase) {
        return failure(TradeStatus::ITEM_NOT_OFFERED, offer->itemId, quantity);
    }

    const TradeStatus tradableStatus = validateTradable(offer->itemId);
    if (tradableStatus != TradeStatus::SUCCESS) {
        return failure(tradableStatus, offer->itemId, quantity);
    }

    const auto unitPrice = priceResolver.getBuyPrice(offer->itemId);
    if (!unitPrice.has_value()) {
        return failure(TradeStatus::PRICE_UNAVAILABLE, offer->itemId, quantity);
    }
    const auto totalPrice = checkedTotal(*unitPrice, quantity);
    if (!totalPrice.has_value()) {
        return failure(TradeStatus::PRICE_OVERFLOW, offer->itemId, quantity);
    }
    if (player.getGoldenCoins() < *totalPrice) {
        return failure(TradeStatus::INSUFFICIENT_GOLD, offer->itemId, quantity);
    }

    const auto item = ItemFactory::createFromCatalog(static_cast<uint16_t>(offer->itemId));
    if (!item.has_value()) {
        return failure(TradeStatus::UNKNOWN_ITEM, offer->itemId, quantity);
    }
    if (availableInventorySpace(player, *item) < quantity) {
        return failure(TradeStatus::INVENTORY_FULL, offer->itemId, quantity);
    }

    if (!addQuantity(player, *item, quantity)) {
        return failure(TradeStatus::INVENTORY_FULL, offer->itemId, quantity);
    }
    if (!player.deductGoldenCoins(*totalPrice)) {
        removeQuantity(player, *item, quantity);
        return failure(TradeStatus::INSUFFICIENT_GOLD, offer->itemId, quantity);
    }

    return TradeResult{TradeStatus::SUCCESS, offer->itemId, quantity, *unitPrice, *totalPrice};
}

TradeResult MerchantManager::sellSingleQuality(Player& player, ItemId itemId, uint32_t quantity,
                                               QualityLevel quality) const {
    const auto unitPrice = priceResolver.getSellPrice(itemId, quality);
    if (!unitPrice.has_value()) {
        return failure(TradeStatus::PRICE_UNAVAILABLE, itemId, quantity);
    }
    const auto totalPrice = checkedTotal(*unitPrice, quantity);
    if (!totalPrice.has_value()) {
        return failure(TradeStatus::PRICE_OVERFLOW, itemId, quantity);
    }
    if (static_cast<uint64_t>(player.getGoldenCoins()) + *totalPrice >
        std::numeric_limits<uint32_t>::max()) {
        return failure(TradeStatus::PRICE_OVERFLOW, itemId, quantity);
    }

    const auto item = ItemFactory::createFromCatalog(static_cast<uint16_t>(itemId), quality);
    if (!item.has_value()) {
        return failure(TradeStatus::UNKNOWN_ITEM, itemId, quantity);
    }
    if (matchingQuantity(player, *item) < quantity) {
        return failure(TradeStatus::INSUFFICIENT_ITEMS, itemId, quantity);
    }

    if (!removeQuantity(player, *item, quantity)) {
        return failure(TradeStatus::INSUFFICIENT_ITEMS, itemId, quantity);
    }
    player.addGoldenCoins(*totalPrice);

    return TradeResult{TradeStatus::SUCCESS, itemId, quantity, *unitPrice, *totalPrice};
}

TradeResult MerchantManager::sellAnyQuality(Player& player, ItemId itemId,
                                            uint32_t quantity) const {
    struct SaleChunk {
        QualityLevel quality;
        uint32_t amount;
    };

    std::vector<SaleChunk> chunks;
    uint32_t remaining = quantity;
    uint32_t totalPrice = 0;
    QualityLevel firstQuality = QualityLevel::BASE;
    uint32_t firstUnitPrice = 0;
    bool hasFirst = false;
    bool mixedQuality = false;

    const uint8_t lastQuality = static_cast<uint8_t>(QualityLevel::PERFECT);
    for (uint8_t value = 0; value <= lastQuality && remaining > 0; ++value) {
        const auto quality = static_cast<QualityLevel>(value);
        const auto item = ItemFactory::createFromCatalog(static_cast<uint16_t>(itemId), quality);
        if (!item.has_value()) {
            return failure(TradeStatus::UNKNOWN_ITEM, itemId, quantity);
        }

        const uint32_t available = matchingQuantity(player, *item);
        if (available == 0) {
            continue;
        }

        const auto unitPrice = priceResolver.getSellPrice(itemId, quality);
        if (!unitPrice.has_value()) {
            return failure(TradeStatus::PRICE_UNAVAILABLE, itemId, quantity);
        }

        const uint32_t amount = std::min(remaining, available);
        const auto subtotal = checkedTotal(*unitPrice, amount);
        if (!subtotal.has_value() ||
            static_cast<uint64_t>(totalPrice) + *subtotal > std::numeric_limits<uint32_t>::max()) {
            return failure(TradeStatus::PRICE_OVERFLOW, itemId, quantity);
        }

        totalPrice += *subtotal;
        chunks.push_back(SaleChunk{quality, amount});
        remaining -= amount;

        if (!hasFirst) {
            firstQuality = quality;
            firstUnitPrice = *unitPrice;
            hasFirst = true;
        } else if (quality != firstQuality) {
            mixedQuality = true;
        }
    }

    if (remaining > 0) {
        return failure(TradeStatus::INSUFFICIENT_ITEMS, itemId, quantity);
    }
    if (static_cast<uint64_t>(player.getGoldenCoins()) + totalPrice >
        std::numeric_limits<uint32_t>::max()) {
        return failure(TradeStatus::PRICE_OVERFLOW, itemId, quantity);
    }

    for (const SaleChunk& chunk: chunks) {
        const auto item =
                ItemFactory::createFromCatalog(static_cast<uint16_t>(itemId), chunk.quality);
        if (!item.has_value()) {
            return failure(TradeStatus::UNKNOWN_ITEM, itemId, quantity);
        }
        if (!removeQuantity(player, *item, chunk.amount)) {
            return failure(TradeStatus::INSUFFICIENT_ITEMS, itemId, quantity);
        }
    }
    player.addGoldenCoins(totalPrice);

    return TradeResult{
            TradeStatus::SUCCESS, itemId,      quantity, mixedQuality ? 0u : firstUnitPrice,
            totalPrice,           mixedQuality};
}

TradeResult MerchantManager::sell(Player& player, const Merchant& merchant,
                                  const std::string& productKey, uint32_t quantity,
                                  std::optional<QualityLevel> quality) const {
    if (quantity == 0) {
        return failure(TradeStatus::INVALID_QUANTITY);
    }

    const auto offer = merchant.findOffer(productKey);
    if (!offer.has_value()) {
        return failure(TradeStatus::UNKNOWN_PRODUCT);
    }
    if (!offer->acceptedForSale) {
        return failure(TradeStatus::ITEM_NOT_ACCEPTED, offer->itemId, quantity);
    }

    const TradeStatus tradableStatus = validateTradable(offer->itemId);
    if (tradableStatus != TradeStatus::SUCCESS) {
        return failure(tradableStatus, offer->itemId, quantity);
    }

    if (quality.has_value()) {
        return sellSingleQuality(player, offer->itemId, quantity, *quality);
    }
    return sellAnyQuality(player, offer->itemId, quantity);
}
