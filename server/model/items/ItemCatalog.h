#pragma once
#include <unordered_map>

#include "ItemDefinition.h"
#include "common/constants/model/ItemId.h"

class ItemCatalog {
private:
    std::unordered_map<ItemId, ItemDefinition> catalog;

    ItemCatalog();

public:
    static const ItemCatalog& getInstance();

    const ItemDefinition* getDefinition(ItemId id) const;
    bool exists(ItemId id) const;
};
