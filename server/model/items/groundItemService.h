#pragma once

#include <vector>

#include "server/model/items/groundItem.h"

class GroundItemService {
public:
    void drop(const ItemStack& stack, const MapPosition& position);
    const std::vector<GroundItem>& getItems() const { return items; }

private:
    std::vector<GroundItem> items;
};
