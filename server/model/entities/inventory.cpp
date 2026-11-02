#include "server/model/entities/inventory.h"

#include <algorithm>
#include <numeric>
Inventory::Inventory(uint8_t capacity): capacity(capacity) { slots.resize(capacity, std::nullopt); }

bool Inventory::addItem(const ItemStack& stackToAdd) {
    if (stackToAdd.item.isTool) {
        for (auto& slot: slots) {
            if (!slot.has_value()) {
                slot = ItemStack{stackToAdd.item, 1};
                return true;
            }
        }
        return false;
    }
    if (!canAdd(stackToAdd))
        return false;

    uint8_t remaining = stackToAdd.quantity;

    // llenar slots existentes del mismo item y quality
    for (uint8_t i = 0; i < capacity; i++) {
        if (remaining == 0)
            break;
        if (slotCanAccept(stackToAdd, i)) {
            uint8_t toAdd = std::min(
                    remaining, static_cast<uint8_t>(ItemStack::MAX_STACK - slots[i]->quantity));
            slots[i]->quantity += toAdd;
            remaining -= toAdd;
        }
    }

    // slots vacíos para lo que quede
    for (uint8_t i = 0; i < capacity; i++) {
        if (remaining == 0)
            break;
        if (!slots[i].has_value()) {
            uint8_t toAdd = std::min(remaining, ItemStack::MAX_STACK);
            slots[i] = ItemStack{stackToAdd.item, toAdd};
            remaining -= toAdd;
        }
    }

    return true;
}

bool Inventory::removeItem(uint8_t slotIndex, uint8_t quantity) {
    if (slotIndex >= capacity || !slots[slotIndex].has_value()) {
        return false;
    }

    auto& slot = slots[slotIndex];

    if (isTool(slotIndex)) {
        return false;
    }
    if (slot->quantity < quantity) {
        return false;
    }
    if (slot->quantity == quantity) {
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
bool Inventory::canAdd(const ItemStack& stack) const {
    uint32_t space = 0;
    for (uint8_t i = 0; i < capacity; i++) {
        if (slotCanAccept(stack, i)) {
            space += ItemStack::MAX_STACK - slots[i]->quantity;
        } else if (!slots[i].has_value()) {
            space += ItemStack::MAX_STACK;
        }
    }
    return space >= stack.quantity;
}

bool Inventory::removeItemById(const ItemStack& stackToRemove) {
    if (countItem(stackToRemove.item) < stackToRemove.quantity)
        return false;

    uint8_t remaining = stackToRemove.quantity;

    for (uint8_t i = 0; i < capacity; i++) {
        if (remaining == 0)
            break;
        if (!slots[i].has_value())
            continue;
        if (slots[i]->item.id != stackToRemove.item.id ||
            slots[i]->item.quality != stackToRemove.item.quality)
            continue;
        if (slots[i]->quantity <= remaining) {
            remaining -= slots[i]->quantity;
            slots[i] = std::nullopt;
        } else {
            slots[i]->quantity -= remaining;
            remaining = 0;
        }
    }
    return true;
}

uint8_t Inventory::countItem(const Item& item) const {
    uint32_t total = 0;
    for (const auto& slot: slots) {
        if (slot.has_value() && slot->item.id == item.id && slot->item.quality == item.quality) {
            // cppcheck-suppress useStlAlgorithm
            total += slot->quantity;
        }
    }
    return static_cast<uint8_t>(std::min(total, 255u));
}

uint32_t Inventory::countItem(uint16_t itemId) const {
    uint32_t total = 0;
    for (const auto& slot: slots) {
        if (slot.has_value() && slot->item.id == itemId) {
            // cppcheck-suppress useStlAlgorithm
            total += slot->quantity;
        }
    }
    return total;
}

// metodo privado
bool Inventory::slotCanAccept(const ItemStack& stack, uint8_t indexSlot) const {
    if (!slots[indexSlot].has_value())
        return false;
    const ItemStack& slot = slots[indexSlot].value();
    return slot.item.id == stack.item.id && slot.item.quality == stack.item.quality &&
           !slot.isFull();
}
