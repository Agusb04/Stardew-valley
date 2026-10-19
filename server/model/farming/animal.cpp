#include "server/model/farming/animal.h"

FarmAnimal::FarmAnimal(uint16_t id, AnimalType type): id(id), type(type) {
    if (type == AnimalType::CHICKEN) {
        days_since_last_production = 0;
    }
}

void FarmAnimal::advance_day() {
    days_since_last_production++;

    if (type == AnimalType::CHICKEN) {
        // Las gallinas ponen huevos todos los días sin interacción previa necesaria
        has_product_ready = true;
    } else if (type == AnimalType::COW) {
        // Las vacas producen leche cada dos días
        if (days_since_last_production >= 2) {
            has_product_ready = true;
        }
    }
}

bool FarmAnimal::collect_product() {
    if (!has_product_ready) {
        return false;
    }

    has_product_ready = false;
    if (type == AnimalType::COW) {
        days_since_last_production = 0;  // Reinicia el contador de 2 días para la leche
    }
    return true;
}

uint8_t FarmAnimal::get_max_limit(AnimalType type) { return (type == AnimalType::COW) ? 5 : 10; }

uint32_t FarmAnimal::get_buy_price(AnimalType type) { return (type == AnimalType::COW) ? 80 : 20; }

uint32_t FarmAnimal::get_product_sell_price(AnimalType type) {
    return (type == AnimalType::COW) ? 30 : 3;
}