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
    bool is_tool{false};  // Las herramientas no se pueden destruir ni vender
};

struct ItemStack {
    Item item;
    uint8_t quantity{1};
    static constexpr uint8_t MAX_STACK = 50;

    bool is_full() const { return quantity >= MAX_STACK; }
};

class Inventory {
private:
    std::vector<std::optional<ItemStack>> slots;
    uint8_t capacity;

public:
    explicit Inventory(uint8_t capacity = 9);

    bool add_item(const Item& item, uint8_t quantity = 1);
    bool remove_item(uint8_t slot_index, uint8_t quantity = 1);

    std::optional<ItemStack> get_slot(uint8_t slot_index) const;
    bool is_tool(uint8_t slot_index) const;

    uint8_t get_capacity() const { return capacity; }
};