#include "server/model/entities/inventory.h"

#include <algorithm>

Inventory::Inventory(uint8_t capacity): capacity(capacity) { slots.resize(capacity, std::nullopt); }

bool Inventory::add_item(const Item& item, uint8_t quantity) {
    // 1. Intentar apilar en slots existentes del mismo item (si no es herramienta)
    if (!item.is_tool) {
        for (auto& slot: slots) {
            if (slot.has_value() && slot->item.id == item.id && !slot->is_full()) {
                uint8_t space_left = ItemStack::MAX_STACK - slot->quantity;
                uint8_t to_add = std::min(quantity, space_left);

                slot->quantity += to_add;
                quantity -= to_add;

                if (quantity == 0)
                    return true;
            }
        }
    }

    for (auto& slot: slots) {
        if (!slot.has_value()) {
            uint8_t to_add = std::min(
                    quantity, static_cast<uint8_t>(item.is_tool ? 1 : ItemStack::MAX_STACK));
            slot = ItemStack{item, to_add};
            quantity -= to_add;

            if (quantity == 0)
                return true;
        }
    }

    return quantity == 0;
}

bool Inventory::remove_item(uint8_t slot_index, uint8_t quantity) {
    if (slot_index >= capacity || !slots[slot_index].has_value()) {
        return false;
    }

    auto& slot = slots[slot_index];

    if (slot->item.is_tool) {
        return false;
    }

    if (slot->quantity <= quantity) {
        slot = std::nullopt;
    } else {
        slot->quantity -= quantity;
    }

    return true;
}

std::optional<ItemStack> Inventory::get_slot(uint8_t slot_index) const {
    if (slot_index >= capacity)
        return std::nullopt;
    return slots[slot_index];
}

bool Inventory::is_tool(uint8_t slot_index) const {
    if (slot_index >= capacity || !slots[slot_index].has_value())
        return false;
    return slots[slot_index]->item.is_tool;
}