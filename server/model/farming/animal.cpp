#include "server/model/farming/animal.h"

FarmAnimal::FarmAnimal(uint16_t id, AnimalType type): id(id), type(type) {
    if (type == AnimalType::CHICKEN || type == AnimalType::COW) {
        daysSinceLastProduction = 0;
    }
}

void FarmAnimal::advanceDay() {
    daysSinceLastProduction++;

    if (type == AnimalType::CHICKEN) {
        // Las gallinas ponen huevos todos los días sin interacción previa necesaria
        hasProductReady = true;
        daysSinceLastProduction = 0;  // Reinicia el contador de días para la producción diaria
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