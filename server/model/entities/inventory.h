#ifndef INVENTORY_H
#define INVENTORY_H
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "common/constants/model/ItemType.h"
#include "common/constants/model/QualityLevel.h"
#include "server/model/entities/item.h"
static constexpr uint8_t INVENTORY_CAPACITY = 9;
class Inventory {
private:
    std::vector<std::optional<ItemStack>> inventorySlots;
    uint8_t capacity;
    bool slotCanAccept(const ItemStack& stack, uint8_t indexSlot) const;

public:
    explicit Inventory(uint8_t capacity = INVENTORY_CAPACITY);

    bool addItem(const ItemStack& item);
    bool removeItem(uint8_t slotIndex, uint8_t quantity);

    std::optional<ItemStack> getSlot(uint8_t slotIndex) const;
    bool isTool(uint8_t slotIndex) const;
    uint8_t getCapacity() const { return capacity; }

    bool canAdd(const ItemStack& item) const;
    // Operaciones por (ítem, cantidad): encapsulan el apilado y el recorrido de slots.
    uint32_t totalOf(const Item& item) const;
    uint32_t spaceFor(const Item& item) const;
    bool addQuantity(const Item& item, uint32_t quantity);
    bool removeQuantity(const Item& item, uint32_t quantity);
    uint8_t countItem(const Item& item) const;
    uint32_t countItem(uint16_t itemId) const;
    bool removeItemById(const ItemStack& stackToRemove);
    // Restauración desde un guardado: deja vacío el inventario y pone `stack` en el slot.
    void clear();
    bool setSlot(uint8_t slotIndex, const ItemStack& stack);
};
#endif
