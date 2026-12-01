#include "server/model/entities/inventory.h"

#include <algorithm>
#include <numeric>
Inventory::Inventory(uint8_t capacity): capacity(capacity) {
    inventorySlots.resize(capacity, std::nullopt);
}

bool Inventory::addItem(const ItemStack& stackToAdd) {
    if (stackToAdd.item.isTool) {
        for (auto& slot: inventorySlots) {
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

    // llenar inventorySlots existentes del mismo item y quality
    for (uint8_t i = 0; i < capacity; i++) {
        if (remaining == 0)
            break;
        if (slotCanAccept(stackToAdd, i)) {
            uint8_t toAdd = std::min(remaining, static_cast<uint8_t>(ItemStack::MAX_STACK -
                                                                     inventorySlots[i]->quantity));
            inventorySlots[i]->quantity += toAdd;
            remaining -= toAdd;
        }
    }

    // inventorySlots vacíos para lo que quede
    for (uint8_t i = 0; i < capacity; i++) {
        if (remaining == 0)
            break;
        if (!inventorySlots[i].has_value()) {
            uint8_t toAdd = std::min(remaining, ItemStack::MAX_STACK);
            inventorySlots[i] = ItemStack{stackToAdd.item, toAdd};
            remaining -= toAdd;
        }
    }

    return true;
}

namespace {

bool sameKind(const ItemStack& stack, const Item& item) {
    return stack.item.id == item.id && stack.item.quality == item.quality;
}

}  // namespace

uint32_t Inventory::totalOf(const Item& item) const {
    return std::accumulate(inventorySlots.begin(), inventorySlots.end(), uint32_t{0},
                           [&item](uint32_t total, const auto& slot) {
                               if (slot.has_value() && sameKind(*slot, item)) {
                                   return total + slot->quantity;
                               }
                               return total;
                           });
}

uint32_t Inventory::spaceFor(const Item& item) const {
    if (item.isTool) {
        return static_cast<uint32_t>(
                std::count_if(inventorySlots.begin(), inventorySlots.end(),
                              [](const auto& slot) { return !slot.has_value(); }));
    }

    uint32_t space = 0;
    for (const auto& slot: inventorySlots) {
        if (!slot.has_value()) {
            space += ItemStack::MAX_STACK;
        } else if (sameKind(*slot, item)) {
            space += ItemStack::MAX_STACK - slot->quantity;
        }
    }
    return space;
}

bool Inventory::addQuantity(const Item& item, uint32_t quantity) {
    if (spaceFor(item) < quantity) {
        return false;
    }
    uint32_t remaining = quantity;
    while (remaining > 0) {
        const auto chunk = static_cast<uint8_t>(
                std::min<uint32_t>(remaining, static_cast<uint32_t>(ItemStack::MAX_STACK)));
        if (!addItem(ItemStack{item, chunk})) {
            return false;
        }
        remaining -= chunk;
    }
    return true;
}

bool Inventory::removeQuantity(const Item& item, uint32_t quantity) {
    if (totalOf(item) < quantity) {
        return false;
    }
    uint32_t remaining = quantity;
    for (uint8_t i = 0; i < capacity && remaining > 0; ++i) {
        if (!inventorySlots[i].has_value() || !sameKind(*inventorySlots[i], item)) {
            continue;
        }
        const auto chunk =
                static_cast<uint8_t>(std::min<uint32_t>(remaining, inventorySlots[i]->quantity));
        if (!removeItem(i, chunk)) {
            return false;
        }
        remaining -= chunk;
    }
    return remaining == 0;
}

bool Inventory::removeItem(uint8_t slotIndex, uint8_t quantity) {
    if (slotIndex >= capacity || !inventorySlots[slotIndex].has_value()) {
        return false;
    }

    auto& slot = inventorySlots[slotIndex];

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
    return inventorySlots[slotIndex];
}

bool Inventory::isTool(uint8_t slotIndex) const {
    if (slotIndex >= capacity || !inventorySlots[slotIndex].has_value())
        return false;
    return inventorySlots[slotIndex]->item.isTool;
}
bool Inventory::canAdd(const ItemStack& stack) const {
    uint32_t space = 0;
    for (uint8_t i = 0; i < capacity; i++) {
        if (slotCanAccept(stack, i)) {
            space += ItemStack::MAX_STACK - inventorySlots[i]->quantity;
        } else if (!inventorySlots[i].has_value()) {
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
        if (!inventorySlots[i].has_value())
            continue;
        if (inventorySlots[i]->item.id != stackToRemove.item.id ||
            inventorySlots[i]->item.quality != stackToRemove.item.quality)
            continue;
        if (inventorySlots[i]->quantity <= remaining) {
            remaining -= inventorySlots[i]->quantity;
            inventorySlots[i] = std::nullopt;
        } else {
            inventorySlots[i]->quantity -= remaining;
            remaining = 0;
        }
    }
    return true;
}

uint8_t Inventory::countItem(const Item& item) const {
    uint32_t total = 0;
    for (const auto& slot: inventorySlots) {
        if (slot.has_value() && slot->item.id == item.id && slot->item.quality == item.quality) {
            // cppcheck-suppress useStlAlgorithm
            total += slot->quantity;
        }
    }
    return static_cast<uint8_t>(std::min(total, 255u));
}

uint32_t Inventory::countItem(uint16_t itemId) const {
    uint32_t total = 0;
    for (const auto& slot: inventorySlots) {
        if (slot.has_value() && slot->item.id == itemId) {
            // cppcheck-suppress useStlAlgorithm
            total += slot->quantity;
        }
    }
    return total;
}

// metodo privado
bool Inventory::slotCanAccept(const ItemStack& stack, uint8_t indexSlot) const {
    if (!inventorySlots[indexSlot].has_value())
        return false;
    const ItemStack& slot = inventorySlots[indexSlot].value();
    return slot.item.id == stack.item.id && slot.item.quality == stack.item.quality &&
           !slot.isFull();
}

void Inventory::clear() { inventorySlots.assign(capacity, std::nullopt); }

bool Inventory::setSlot(uint8_t slotIndex, const ItemStack& stack) {
    if (slotIndex >= capacity) {
        return false;
    }
    inventorySlots[slotIndex] = stack;
    return true;
}
