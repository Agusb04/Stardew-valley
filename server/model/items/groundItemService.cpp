#include "server/model/items/groundItemService.h"

#include <algorithm>

#include "server/constants/model/TileGrid.h"

std::optional<ItemStack> GroundItemService::takeAt(const MapPosition& cell) {
    const auto found = std::find_if(items.begin(), items.end(), [&cell](const GroundItem& ground) {
        return ground.position.zone == cell.zone &&
               ground.position.dungeonLevel == cell.dungeonLevel &&
               TileGrid::sameTile(ground.position.position, cell.position);
    });
    if (found == items.end()) {
        return std::nullopt;
    }
    ItemStack stack = found->stack;
    items.erase(found);
    return stack;
}

void GroundItemService::drop(const ItemStack& stack, const MapPosition& position) {
    uint8_t remaining = stack.quantity;

    // Se apila con lo que ya haya en el suelo en la misma posición.
    for (auto& ground: items) {
        if (remaining == 0) {
            return;
        }
        if (!(ground.position == position) || ground.stack.item.id != stack.item.id ||
            ground.stack.item.quality != stack.item.quality) {
            continue;
        }
        const uint8_t space = static_cast<uint8_t>(ItemStack::MAX_STACK - ground.stack.quantity);
        const uint8_t toAdd = std::min(remaining, space);
        ground.stack.quantity += toAdd;
        remaining -= toAdd;
    }

    while (remaining > 0) {
        ItemStack dropped = stack;
        dropped.quantity = std::min(remaining, ItemStack::MAX_STACK);
        items.push_back(GroundItem{dropped, position});
        remaining -= dropped.quantity;
    }
}
