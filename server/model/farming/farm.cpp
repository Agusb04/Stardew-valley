#include "server/model/farming/farm.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace {

// Ajustar al tamaño real de un tile del mapa (en unidades de posición)
constexpr float TILE_SIZE = 1.0f;

struct TileIndex {
    int32_t x;
    int32_t y;
};

TileIndex toTileIndex(float x, float y) {
    return {static_cast<int32_t>(std::floor(x / TILE_SIZE)),
            static_cast<int32_t>(std::floor(y / TILE_SIZE))};
}

uint64_t toKey(const TileIndex& index) {
    return (static_cast<uint64_t>(static_cast<uint32_t>(index.x)) << 32) |
           static_cast<uint64_t>(static_cast<uint32_t>(index.y));
}

float distanceBetween(const Position& a, const Position& b) {
    return std::hypot(a.x - b.x, a.y - b.y);
}

}  // namespace

Farm::Farm(const GameConfig& config): config(config) {}

FarmTile& Farm::getOrCreateTile(float x, float y) {
    const TileIndex index = toTileIndex(x, y);
    return tiles
            .try_emplace(toKey(index), static_cast<float>(index.x) * TILE_SIZE,
                         static_cast<float>(index.y) * TILE_SIZE)
            .first->second;
}

FarmTile* Farm::findTile(float x, float y) {
    const auto it = tiles.find(toKey(toTileIndex(x, y)));
    return it == tiles.end() ? nullptr : &it->second;
}

bool Farm::till(float x, float y) { return getOrCreateTile(x, y).till(); }

bool Farm::plant(float x, float y, CropSpecies species) {
    FarmTile* tile = findTile(x, y);
    if (tile == nullptr) {
        return false;
    }

    if (!tile->plantCrop(nextCropId, species, config.crops.at(species))) {
        return false;
    }
    nextCropId++;

    if (tile->needsWater()) {
        pendingNotifications.push_back(
                Notification{NotificationType::WATER_NEEDED, tile->getPosition(), 0});
    }
    return true;
}

bool Farm::water(float x, float y) {
    FarmTile* tile = findTile(x, y);
    if (tile == nullptr || !tile->water()) {
        return false;
    }

    if (tile->needsWater()) {
        pendingNotifications.push_back(
                Notification{NotificationType::WATER_NEEDED, tile->getPosition(), 0});
    }
    return true;
}

std::optional<HarvestResult> Farm::harvest(float x, float y) {
    FarmTile* tile = findTile(x, y);
    if (tile == nullptr) {
        return std::nullopt;
    }

    std::uniform_real_distribution<float> luck(0.0f, config.quality.max_luck_bonus);
    return tile->harvest(luck(rng), config.quality);
}

bool Farm::addAnimal(AnimalType type, const Position& position) {
    const AnimalConfig& animalConfig = config.animals.at(type);

    const auto sameType =
            std::count_if(animals.begin(), animals.end(),
                          [type](const FarmAnimal& a) { return a.getType() == type; });
    if (sameType >= animalConfig.max_per_farm) {
        return false;
    }

    animals.emplace_back(nextAnimalId++, type, position, animalConfig);
    return true;
}

void Farm::dropProduct(AnimalType producer, const Position& position, uint32_t quantity) {
    const auto existing =
            std::find_if(droppedProducts.begin(), droppedProducts.end(),
                         [producer, &position](const AnimalProduct& product) {
                             return product.producer == producer && product.position == position;
                         });
    if (existing != droppedProducts.end()) {
        existing->quantity += quantity;
        return;
    }
    droppedProducts.push_back(AnimalProduct{producer, position, quantity});
}

std::optional<AnimalProduct> Farm::pickUpDroppedProduct(const Position& from, float maxDistance) {
    auto nearest = droppedProducts.end();
    float nearestDistance = maxDistance;

    for (auto it = droppedProducts.begin(); it != droppedProducts.end(); ++it) {
        const float distance = distanceBetween(from, it->position);
        if (distance <= nearestDistance) {
            nearest = it;
            nearestDistance = distance;
        }
    }

    if (nearest == droppedProducts.end()) {
        return std::nullopt;
    }

    const AnimalProduct product = *nearest;
    droppedProducts.erase(nearest);
    return product;
}

std::optional<AnimalProduct> Farm::collectAnimalProduct(const Position& from, float maxDistance) {
    FarmAnimal* nearest = nullptr;
    float nearestDistance = maxDistance;

    for (auto& animal: animals) {
        if (!animal.isProductReady()) {
            continue;
        }
        const float distance = distanceBetween(from, animal.getPosition());
        if (distance <= nearestDistance) {
            nearest = &animal;
            nearestDistance = distance;
        }
    }

    if (nearest == nullptr) {
        return std::nullopt;
    }

    return AnimalProduct{nearest->getType(), nearest->getPosition(), nearest->collectProduct()};
}

void Farm::updateTick(float deltaSeconds) {
    const float secondsPerHour = config.game.day_duration_seconds() / GAME_HOURS_PER_DAY;
    if (secondsPerHour <= 0.0f) {
        return;
    }

    hourAccumulatorSeconds += deltaSeconds;
    while (hourAccumulatorSeconds >= secondsPerHour) {
        hourAccumulatorSeconds -= secondsPerHour;
        updateHourlyTick();
    }
}

void Farm::updateHourlyTick() {
    for (auto& [key, tile]: tiles) {
        tile.updateHourlyTick();
    }
}

void Farm::advanceDay() {
    hourAccumulatorSeconds = 0.0f;

    for (auto& [key, tile]: tiles) {
        tile.advanceDay();
        if (tile.hasCrop() && tile.needsWater()) {
            pendingNotifications.push_back(
                    Notification{NotificationType::WATER_NEEDED, tile.getPosition(), 0});
        }
    }

    for (auto& animal: animals) {
        const bool hadProduct = animal.isProductReady();
        const NotificationType productType = animal.getType() == AnimalType::COW ?
                                                     NotificationType::MILK_READY :
                                                     NotificationType::EGGS_READY;
        const uint8_t dropped = animal.advanceDay();

        if (!hadProduct && animal.isProductReady()) {
            pendingNotifications.push_back(
                    Notification{productType, animal.getPosition(), animal.getProductQuantity()});
        }
        if (dropped > 0) {
            dropProduct(animal.getType(), animal.getPosition(), dropped);
            pendingNotifications.push_back(
                    Notification{productType, animal.getPosition(), dropped});
        }
    }
}

std::vector<Notification> Farm::takeNotifications() {
    std::vector<Notification> notifications;
    notifications.swap(pendingNotifications);
    return notifications;
}
