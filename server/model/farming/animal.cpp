#include "server/model/farming/animal.h"

#include <cmath>

namespace {

constexpr float WANDER_RADIUS = 1.5f;    // celdas alrededor del lugar donde se colocó
constexpr float WANDER_SPEED = 0.45f;    // celdas por segundo
constexpr float WANDER_REST_MIN = 1.5f;  // segundos quieto entre paso y paso
constexpr float WANDER_REST_MAX = 5.0f;
constexpr float WANDER_RETRY_SECONDS = 1.0f;  // si el destino elegido no se puede pisar

}  // namespace

FarmAnimal::FarmAnimal(uint16_t id, AnimalType type, const Position& startPosition,
                       const AnimalConfig& config):
        id(id),
        type(type),
        position(startPosition),
        productionIntervalDays(config.production_interval_days),
        productQuantity(config.product_quantity),
        dropsOnGround(config.drops_on_ground),
        home(startPosition),
        target(startPosition) {}

void FarmAnimal::wander(float deltaSeconds, std::mt19937& rng,
                        const std::function<bool(const Position&)>& walkable) {
    if (restSeconds > 0.0f) {
        restSeconds -= deltaSeconds;
        return;
    }

    if (!hasTarget) {
        std::uniform_real_distribution<float> angle(0.0f, 6.2831853f);
        std::uniform_real_distribution<float> radius(0.3f, WANDER_RADIUS);
        const float a = angle(rng);
        const float r = radius(rng);
        const Position candidate{home.x + std::cos(a) * r, home.y + std::sin(a) * r};
        if (walkable(candidate)) {
            target = candidate;
            hasTarget = true;
        } else {
            restSeconds = WANDER_RETRY_SECONDS;
        }
        return;
    }

    const float dx = target.x - position.x;
    const float dy = target.y - position.y;
    const float distance = std::hypot(dx, dy);
    const float step = WANDER_SPEED * deltaSeconds;
    if (distance <= step) {
        position = target;
        hasTarget = false;
        std::uniform_real_distribution<float> rest(WANDER_REST_MIN, WANDER_REST_MAX);
        restSeconds = rest(rng);
        return;
    }

    const Position next{position.x + dx / distance * step, position.y + dy / distance * step};
    if (!walkable(next)) {
        hasTarget = false;
        restSeconds = WANDER_RETRY_SECONDS;
        return;
    }
    position = next;
}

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
