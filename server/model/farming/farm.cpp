#include "server/model/farming/farm.h"

#include <algorithm>
#include <unordered_map>
#include <utility>
#include <vector>

#include "server/constants/model/TileGrid.h"
#include "server/contracts/persistence/SaveError.h"

namespace {

uint64_t toKey(const TileGrid::Index& index) {
    return (static_cast<uint64_t>(static_cast<uint32_t>(index.x)) << 32) |
           static_cast<uint64_t>(static_cast<uint32_t>(index.y));
}

}  // namespace

Farm::Farm(const GameConfig& config): config(config) {}

FarmTile& Farm::getOrCreateTile(float x, float y) {
    const TileGrid::Index index = TileGrid::toIndex(Position{x, y});
    const Position tileOrigin = TileGrid::origin(index);
    return tiles.try_emplace(toKey(index), tileOrigin.x, tileOrigin.y).first->second;
}

FarmTile* Farm::findTile(float x, float y) {
    const auto it = tiles.find(toKey(TileGrid::toIndex(Position{x, y})));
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
    const auto existing = std::find_if(droppedProducts.begin(), droppedProducts.end(),
                                       [producer, &position](const AnimalProduct& product) {
                                           return product.producer == producer &&
                                                  TileGrid::sameTile(product.position, position);
                                       });
    if (existing != droppedProducts.end()) {
        existing->quantity += quantity;
        return;
    }
    droppedProducts.push_back(AnimalProduct{producer, position, quantity});
}

std::optional<AnimalProduct> Farm::pickUpDroppedProductAt(const Position& tilePosition) {
    const auto product =
            std::find_if(droppedProducts.begin(), droppedProducts.end(),
                         [&tilePosition](const AnimalProduct& candidate) {
                             return TileGrid::sameTile(candidate.position, tilePosition);
                         });

    if (product == droppedProducts.end()) {
        return std::nullopt;
    }

    const AnimalProduct collected = *product;
    droppedProducts.erase(product);
    return collected;
}

std::optional<AnimalProduct> Farm::collectAnimalProductAt(const Position& tilePosition) {
    const auto animal = std::find_if(
            animals.begin(), animals.end(), [&tilePosition](const FarmAnimal& candidate) {
                return candidate.isProductReady() &&
                       TileGrid::sameTile(candidate.getPosition(), tilePosition);
            });

    if (animal == animals.end()) {
        return std::nullopt;
    }

    return AnimalProduct{animal->getType(), animal->getPosition(), animal->collectProduct()};
}

void Farm::updateTick(float deltaSeconds) {
    if (walkableCheck) {
        for (FarmAnimal& animal: animals) {
            animal.wander(deltaSeconds, rng, walkableCheck);
        }
    }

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
    for (auto& entry: tiles) {
        entry.second.updateHourlyTick();
    }
}

void Farm::advanceDay() {
    hourAccumulatorSeconds = 0.0f;

    for (auto& entry: tiles) {
        FarmTile& tile = entry.second;

        const bool wasReady =
                tile.hasCrop() && tile.getCrop() != nullptr && tile.getCrop()->isReadyForHarvest();
        tile.advanceDay();
        if (tile.hasCrop() && tile.needsWater()) {
            pendingNotifications.push_back(
                    Notification{NotificationType::WATER_NEEDED, tile.getPosition(), 0});
        }
        if (!wasReady && tile.hasCrop() && tile.getCrop() != nullptr &&
            tile.getCrop()->isReadyForHarvest()) {
            pendingNotifications.push_back(
                    Notification{NotificationType::CROPS_READY, tile.getPosition(), 0});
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

bool Farm::removeAnimal(AnimalType type) {
    const auto it = std::find_if(animals.begin(), animals.end(), [type](const FarmAnimal& animal) {
        return animal.getType() == type;
    });
    if (it == animals.end()) {
        return false;
    }
    animals.erase(it);
    return true;
}

void Farm::careAllCrops() {
    for (auto& entry: tiles) {
        FarmTile& tile = entry.second;
        // Cada especie pide varios riegos por día: se riega hasta cubrir el requerimiento.
        while (tile.hasCrop() && tile.water()) {}
    }
}

void Farm::careAllAnimals() {
    for (auto& animal: animals) {
        const uint8_t stored = animal.collectProduct();
        if (stored > 0) {
            dropProduct(animal.getType(), animal.getPosition(), stored);
        }
        const uint8_t produced = animal.advanceDay();
        if (produced > 0) {
            dropProduct(animal.getType(), animal.getPosition(), produced);
        }
    }
}

std::vector<Notification> Farm::takeNotifications() {
    std::vector<Notification> notifications;
    notifications.swap(pendingNotifications);
    return notifications;
}

FarmSave Farm::toSave() const {
    FarmSave save;
    save.tiles.reserve(tiles.size());
    for (const auto& [key, tile]: tiles) {
        save.tiles.push_back(tile.toSave());
    }
    std::sort(save.tiles.begin(), save.tiles.end(), [](const TileSave& a, const TileSave& b) {
        return a.x != b.x ? a.x < b.x : a.y < b.y;
    });
    for (const FarmAnimal& animal: animals) {
        save.animals.push_back(animal.toSave());
    }
    for (const AnimalProduct& product: droppedProducts) {
        save.droppedProducts.push_back(DroppedProductSave{static_cast<uint8_t>(product.producer),
                                                          product.position.x, product.position.y,
                                                          product.quantity});
    }
    save.nextCropId = nextCropId;
    save.nextAnimalId = nextAnimalId;
    save.hourAccumulatorSeconds = hourAccumulatorSeconds;
    return save;
}

void Farm::restore(const FarmSave& save) {
    // El acumulador siempre queda por debajo de una hora de juego; un valor mayor (o NaN) haría
    // girar el while de updateTick durante mucho tiempo.
    const float secondsPerHour = config.game.day_duration_seconds() / GAME_HOURS_PER_DAY;
    if (!(save.hourAccumulatorSeconds >= 0.0f && save.hourAccumulatorSeconds <= secondsPerHour)) {
        throw SaveError("Guardado inválido: acumulador de la granja fuera de rango");
    }
    // Se arma todo aparte y recién al final se reemplaza: un guardado inválido no deja la granja a
    // medias.
    std::unordered_map<uint64_t, FarmTile> restoredTiles;
    for (const TileSave& tileSave: save.tiles) {
        FarmTile tile(tileSave.x, tileSave.y);
        tile.restore(tileSave, config.crops);
        restoredTiles.emplace(toKey(TileGrid::toIndex(Position{tileSave.x, tileSave.y})),
                              std::move(tile));
    }

    std::vector<FarmAnimal> restoredAnimals;
    for (const AnimalSave& animalSave: save.animals) {
        const auto type = static_cast<AnimalType>(animalSave.type);
        const auto configIt = config.animals.find(type);
        if (configIt == config.animals.end()) {
            throw SaveError("Guardado inválido: tipo de animal desconocido");
        }
        FarmAnimal animal(animalSave.id, type, Position{animalSave.x, animalSave.y},
                          configIt->second);
        animal.restoreProgress(animalSave.daysSinceLastProduction, animalSave.productReady);
        restoredAnimals.push_back(animal);
    }

    std::vector<AnimalProduct> restoredProducts;
    for (const DroppedProductSave& product: save.droppedProducts) {
        // cppcheck-suppress useStlAlgorithm
        restoredProducts.push_back(AnimalProduct{static_cast<AnimalType>(product.producer),
                                                 Position{product.x, product.y}, product.quantity});
    }

    tiles = std::move(restoredTiles);
    animals = std::move(restoredAnimals);
    droppedProducts = std::move(restoredProducts);
    pendingNotifications.clear();
    nextCropId = save.nextCropId;
    nextAnimalId = save.nextAnimalId;
    hourAccumulatorSeconds = save.hourAccumulatorSeconds;
}
