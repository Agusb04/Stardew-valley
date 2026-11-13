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

AnimalSave FarmAnimal::toSave() const {
    AnimalSave save;
    save.id = id;
    save.type = static_cast<uint8_t>(type);
    save.x = position.x;
    save.y = position.y;
    save.daysSinceLastProduction = daysSinceLastProduction;
    save.productReady = hasProductReady;
    return save;
}

void FarmAnimal::restoreProgress(uint8_t daysSinceProduction, bool productReady) {
    daysSinceLastProduction = daysSinceProduction;
    hasProductReady = productReady;
}
