#ifndef ITEM_H
#define ITEM_H
#include <cstdint>
#include <string>
#include <vector>

#include "common/constants/model/ItemType.h"
#include "common/constants/model/QualityLevel.h"
struct Item {
    uint16_t id{};
    std::string name;
    ItemType type{};
    bool isTool{false};      // Las herramientas no se pueden destruir ni vender
    QualityLevel quality{};  // Mismo id y misma calidad se apilan juntos
};

struct ItemStack {
    Item item{};
    uint8_t quantity{1};
    static constexpr uint8_t MAX_STACK = 50;

    bool isFull() const { return quantity >= MAX_STACK; }
};
#endif
