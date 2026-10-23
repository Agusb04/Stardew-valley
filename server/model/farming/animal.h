#pragma once

#include <cstdint>

#include "common/constants/model/AnimalType.h"

class FarmAnimal {
private:
    uint16_t id;
    AnimalType type;

    uint8_t daysSinceLastProduction{0};
    bool hasProductReady{false};

public:
    FarmAnimal(uint16_t id, AnimalType type);

    // Transición de día
    void advanceDay();

    // Recolección de productos
    bool collectProduct();

    // Getters y Consultas
    uint16_t getId() const { return id; }
    AnimalType getType() const { return type; }
    bool isProductReady() const { return hasProductReady; }
};