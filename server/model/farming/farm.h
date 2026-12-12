#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <random>
#include <unordered_map>
#include <utility>
#include <vector>

#include "common/config/game_config.h"
#include "common/constants/model/AnimalType.h"
#include "common/constants/model/Position.h"
#include "common/notifications/Notification.h"
#include "server/contracts/persistence/SaveData.h"
#include "server/model/farming/animal.h"
#include "server/model/farming/farmTile.h"

// Producto de un animal (huevos o leche): suelto en el suelo o recién recolectado.
// El paso a Item (id, nombre, tipo) lo hace quien lo recibe.
struct AnimalProduct {
    AnimalType producer{};
    Position position;
    uint32_t quantity = 0;
};

class Farm {
private:
    const GameConfig& config;
    std::mt19937 rng{std::random_device{}()};

    // Clave: índice de tile (x, y) empaquetado en 64 bits
    std::unordered_map<uint64_t, FarmTile> tiles;
    std::vector<FarmAnimal> animals;
    std::vector<AnimalProduct> droppedProducts;
    std::vector<Notification> pendingNotifications;

    std::function<bool(const Position&)> walkableCheck;
    uint16_t nextCropId{1};
    uint16_t nextAnimalId{1};
    float hourAccumulatorSeconds{0.0f};

    FarmTile& getOrCreateTile(float x, float y);
    FarmTile* findTile(float x, float y);
    void dropProduct(AnimalType producer, const Position& position, uint32_t quantity);

public:
    explicit Farm(const GameConfig& config);

    // Dónde pueden caminar los animales (sin esto se quedan quietos).
    void setWalkableCheck(std::function<bool(const Position&)> walkable) {
        walkableCheck = std::move(walkable);
    }

    Farm(const Farm&) = delete;
    Farm& operator=(const Farm&) = delete;
    Farm(Farm&&) = delete;
    Farm& operator=(Farm&&) = delete;

    // Acciones sobre la tierra (x, y es la posición del mundo; se resuelve a su tile)
    bool till(float x, float y);
    bool plant(float x, float y, CropSpecies species);
    bool water(float x, float y);
    std::optional<HarvestResult> harvest(float x, float y);

    // Animales. Devuelve false si se alcanzó max_per_farm de ese tipo.
    bool addAnimal(AnimalType type, const Position& position);

    // Venta de animales: quita el primero del tipo indicado.
    bool removeAnimal(AnimalType type);

    // Levanta un producto suelto ubicado en el tile objetivo (huevos).
    std::optional<AnimalProduct> pickUpDroppedProductAt(const Position& tilePosition);

    // Recolecta el producto guardado de un animal ubicado en el tile objetivo (leche).
    std::optional<AnimalProduct> collectAnimalProductAt(const Position& tilePosition);

    // Cheats: riega todos los cultivos que lo necesitan y cosecha el producto de los animales.
    void careAllCrops();
    void careAllAnimals();

    // Transición del tiempo
    void updateTick(float deltaSeconds);
    void updateHourlyTick();
    void advanceDay();

    // Consultas (para armar los snapshots)
    const std::unordered_map<uint64_t, FarmTile>& getTiles() const { return tiles; }
    const std::vector<FarmAnimal>& getAnimals() const { return animals; }
    const std::vector<AnimalProduct>& getDroppedProducts() const { return droppedProducts; }

    // Notificaciones generadas por acciones de granja (agua, leche, huevos).
    std::vector<Notification> takeNotifications();

    // Persistencia. toSave ordena los tiles por posición para que el guardado sea determinista.
    FarmSave toSave() const;
    // Reemplaza todo el estado de la granja. Lanza SaveError ante datos inválidos (en ese caso la
    // granja queda como estaba).
    void restore(const FarmSave& save);
};
