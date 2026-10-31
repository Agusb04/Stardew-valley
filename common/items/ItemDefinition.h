#pragma once
#include <cstdint>
#include <string>

#include "common/constants/model/ItemType.h"

struct ItemDefinition {
    uint16_t id;
    std::string name;            // Nombre legible (ej: "Semilla de Frutilla")
    ItemType type;               // Categoria (SEED, CROP, MINERAL, etc.)
    std::string priceConfigKey;  // Clave en GameConfig::prices (ej: "strawberry")
    bool isTradable;             // true si participa del comercio (buy y/o sell)
};
