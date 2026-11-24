#ifndef TRADE_RESULT_H
#define TRADE_RESULT_H

#include <cstdint>
#include <optional>

#include "common/constants/model/ItemId.h"

enum class TradeStatus : uint8_t {
    SUCCESS,
    INVALID_QUANTITY,
    UNKNOWN_PRODUCT,
    UNKNOWN_ITEM,
    ITEM_NOT_OFFERED,
    ITEM_NOT_ACCEPTED,
    PROTECTED_ITEM,
    PRICE_UNAVAILABLE,
    PRICE_OVERFLOW,
    INSUFFICIENT_GOLD,
    INVENTORY_FULL,
    INSUFFICIENT_ITEMS,
};

struct TradeResult {
    TradeStatus status{TradeStatus::SUCCESS};
    std::optional<ItemId> itemId;
    uint32_t quantity{0};
    uint32_t unitPrice{0};
    uint32_t totalPrice{0};
    // true cuando la venta mezcló unidades de distintas calidades.
    bool mixedQuality{false};

    bool succeeded() const { return status == TradeStatus::SUCCESS; }
};

#endif  // TRADE_RESULT_H
