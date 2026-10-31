#pragma once
#include <unordered_map>

#include "ItemDefinition.h"

class ItemCatalog {
private:
    std::unordered_map<uint16_t, ItemDefinition> catalog;

    ItemCatalog();

public:
    static const ItemCatalog& getInstance();

    const ItemDefinition* getDefinition(uint16_t id) const;
    bool exists(uint16_t id) const;
};
