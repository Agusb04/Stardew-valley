#include "server/model/farming/animal.h"

FarmAnimal::FarmAnimal(uint16_t id, AnimalType type): id(id), type(type) {
    if (type == AnimalType::CHICKEN) {
        daysSinceLastProduction = 0;
    }
}

void FarmAnimal::advanceDay() {
    daysSinceLastProduction++;

    if (type == AnimalType::CHICKEN) {
        // Las gallinas ponen huevos todos los días sin interacción previa necesaria
        hasProductReady = true;
    } else if (type == AnimalType::COW) {
        // Las vacas producen leche cada dos días
        if (daysSinceLastProduction >= 2) {
            hasProductReady = true;
        }
    }
}

bool FarmAnimal::collectProduct() {
    if (!hasProductReady) {
        return false;
    }

    hasProductReady = false;
    if (type == AnimalType::COW) {
        daysSinceLastProduction = 0;  // Reinicia el contador de 2 días para la leche
    }
    return true;
}

uint8_t FarmAnimal::getMaxLimit(AnimalType type) { return (type == AnimalType::COW) ? 5 : 10; }

uint32_t FarmAnimal::getBuyPrice(AnimalType type) { return (type == AnimalType::COW) ? 80 : 20; }

uint32_t FarmAnimal::getProductSellPrice(AnimalType type) {
    return (type == AnimalType::COW) ? 30 : 3;
}