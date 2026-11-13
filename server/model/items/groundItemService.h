#pragma once

#include <utility>
#include <vector>

#include "server/model/items/groundItem.h"

class GroundItemService {
public:
    void drop(const ItemStack& stack, const MapPosition& position);
    const std::vector<GroundItem>& getItems() const { return items; }
    // Persistencia: reemplaza los ítems del suelo.
    void restore(std::vector<GroundItem> restored) { items = std::move(restored); }

private:
    std::vector<GroundItem> items;
};
