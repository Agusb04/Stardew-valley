#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "common/constants/model/ItemType.h"
#include "common/constants/model/QualityLevel.h"

struct Item {
    uint16_t id;
    std::string name;
    ItemType type;
    bool isTool{false};      // Las herramientas no se pueden destruir ni vender
    QualityLevel quality{};  // Mismo id y misma calidad se apilan juntos
};

struct ItemStack {
    Item item;
    uint8_t quantity{1};
    static constexpr uint8_t MAX_STACK = 50;

    bool isFull() const { return quantity >= MAX_STACK; }
};

class Inventory {
private:
    std::vector<std::optional<ItemStack>> slots;
    uint8_t capacity;
    bool slotCanAccept(const ItemStack& stack, uint8_t indexSlot) const;

public:
    explicit Inventory(uint8_t capacity = 9);

    bool addItem(const ItemStack& item);
    bool removeItem(uint8_t slotIndex, uint8_t quantity);

    std::optional<ItemStack> getSlot(uint8_t slotIndex) const;
    bool isTool(uint8_t slotIndex) const;
    uint8_t getCapacity() const { return capacity; }

    bool canAdd(const ItemStack& item) const;
    uint8_t countItem(const Item& item);
    bool removeItemById(const ItemStack& stackToRemove);
};
