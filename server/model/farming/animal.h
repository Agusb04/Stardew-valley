#pragma once

#include <cstdint>

#include "common/config/game_config.h"
#include "common/constants/model/AnimalType.h"
#include "common/constants/model/Position.h"
#include "server/contracts/persistence/SaveData.h"

class FarmAnimal {
private:
    uint16_t id;
    AnimalType type;
    Position position;
    uint8_t productionIntervalDays;
    uint8_t productQuantity;
    bool dropsOnGround;  // true: el producto cae al suelo al producirse (gallina)
                         // false: queda en el animal hasta recolectarlo (vaca)
    uint8_t daysSinceLastProduction{0};
    bool hasProductReady{false};  // Solo se usa si el producto queda guardado

public:
    FarmAnimal(uint16_t id, AnimalType type, const Position& startPosition,
               const AnimalConfig& config);

    // Transición de día. Devuelve cuántas unidades cayeron hoy al suelo, en la posición del
    // animal (0 si no produjo o si el producto queda guardado). El llamador (Farm) tiene que
    // crear el objeto en el suelo, por eso no se puede ignorar el resultado.
    [[nodiscard]] uint8_t advanceDay();

    // Recolección del producto guardado (vaca). Devuelve la cantidad entregada (0 si no había).
    uint8_t collectProduct();

    // Getters y Consultas
    uint16_t getId() const { return id; }
    AnimalType getType() const { return type; }
    Position getPosition() const { return position; }
    uint8_t getProductQuantity() const { return productQuantity; }
    bool isProductReady() const { return hasProductReady; }

    // Persistencia: la producción sale de la config, se guarda solo el progreso.
    AnimalSave toSave() const;
    void restoreProgress(uint8_t daysSinceProduction, bool productReady);
};
