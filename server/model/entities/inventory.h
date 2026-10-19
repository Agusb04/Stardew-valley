#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

enum class ItemType : uint8_t {
    TOOL_PICKAXE,
    TOOL_WATERING_CAN,
    TOOL_SHOVEL,
    TOOL_SWORD,
    SEED,
    CROP,
    MINERAL,
    WOOD,
    STONE
};

struct Item {
    uint16_t id;
    std::string name;
    ItemType type;
    bool isTool{false};  // Las herramientas no se pueden destruir ni vender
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

public:
    explicit Inventory(uint8_t capacity = 9);

    bool addItem(const Item& item, uint8_t quantity = 1);
    bool removeItem(uint8_t slotIndex, uint8_t quantity = 1);

    std::optional<ItemStack> getSlot(uint8_t slotIndex) const;
    bool isTool(uint8_t slotIndex) const;

    uint8_t getCapacity() const { return capacity; }
};