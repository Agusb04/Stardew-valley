#pragma once

#include <cstdint>
#include <optional>

#include "common/constants/model/Position.h"
#include "common/constants/model/SoilState.h"
#include "server/model/farming/crop.h"

class FarmTile {
private:
    Position position;

    SoilState soilState{SoilState::UNTILLED};
    std::optional<Crop> currentCrop{std::nullopt};

public:
    FarmTile(float x, float y);

    // Acciones de la tierra
    bool till();                                           // Acción de la Pala
    bool plantCrop(uint16_t cropId, CropSpecies species);  // Acción de sembrar
    bool water();                                          // Acción de la Regadera

    // Transición de día
    void advanceDay();

    // Consultas
    SoilState getSoilState() const { return soilState; }
    bool hasCrop() const { return currentCrop.has_value(); }

    const Crop* getCrop() const;

    const Position& getPosition() const { return position; }

    bool needsWater() const;
};