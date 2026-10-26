#include "server/model/farming/animal.h"

FarmAnimal::FarmAnimal(uint16_t id, AnimalType type, const Position& startPosition,
                       const AnimalConfig& config):
        id(id),
        type(type),
        position(startPosition),
        productionIntervalDays(config.production_interval_days),
        productQuantity(config.product_quantity),
        dropsOnGround(config.drops_on_ground) {}

uint8_t FarmAnimal::advanceDay() {
    if (hasProductReady)
        return 0;

    daysSinceLastProduction++;
    if (daysSinceLastProduction < productionIntervalDays)
        return 0;

    daysSinceLastProduction = 0;

    if (dropsOnGround)
        return productQuantity;

    hasProductReady = true;
    return 0;
}

uint8_t FarmAnimal::collectProduct() {
    if (!hasProductReady)
        return 0;

    hasProductReady = false;
    return productQuantity;
}
