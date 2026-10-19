#include "server/model/entities/inventory.h"

#include <algorithm>

Inventory::Inventory(uint8_t capacity): capacity(capacity) { slots.resize(capacity, std::nullopt); }

bool Inventory::addItem(const Item& item, uint8_t quantity) {
    // 1. Intentar apilar en slots existentes del mismo item (si no es herramienta)
    if (!item.isTool) {
        for (auto& slot: slots) {
            if (slot.has_value() && slot->item.id == item.id && !slot->isFull()) {
                uint8_t spaceLeft = ItemStack::MAX_STACK - slot->quantity;
                uint8_t toAdd = std::min(quantity, spaceLeft);

                slot->quantity += toAdd;
                quantity -= toAdd;

                if (quantity == 0)
                    return true;
            }
        }
    }

    for (auto& slot: slots) {
        if (!slot.has_value()) {
            uint8_t toAdd = std::min(quantity,
                                     static_cast<uint8_t>(item.isTool ? 1 : ItemStack::MAX_STACK));
            slot = ItemStack{item, toAdd};
            quantity -= toAdd;

            if (quantity == 0)
                return true;
        }
    }

    return quantity == 0;
}

bool Inventory::removeItem(uint8_t slotIndex, uint8_t quantity) {
    if (slotIndex >= capacity || !slots[slotIndex].has_value()) {
        return false;
    }

    auto& slot = slots[slotIndex];

    if (slot->item.isTool) {
        return false;
    }

    if (slot->quantity <= quantity) {
        slot = std::nullopt;
    } else {
        slot->quantity -= quantity;
    }

    return true;
}

std::optional<ItemStack> Inventory::getSlot(uint8_t slotIndex) const {
    if (slotIndex >= capacity)
        return std::nullopt;
    return slots[slotIndex];
}

bool Inventory::isTool(uint8_t slotIndex) const {
    if (slotIndex >= capacity || !slots[slotIndex].has_value())
        return false;
    return slots[slotIndex]->item.isTool;
}