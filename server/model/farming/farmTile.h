#pragma once

#include <cstdint>
#include <optional>

#include "server/model/farming/crop.h"

enum class SoilState : uint8_t { UNTILLED, TILLED };

class FarmTile {
private:
    uint16_t tileX;
    uint16_t tileY;

    SoilState soilState{SoilState::UNTILLED};
    std::optional<Crop> currentCrop{std::nullopt};

public:
    FarmTile(uint16_t x, uint16_t y);

    // Acciones de la tierra
    bool till();                                           // Acción de la Pala
    bool plantCrop(uint16_t cropId, CropSpecies species);  // Acción de sembrar
    bool water();                                          // Acción de la Regadera

    // Transición de día
    void advanceDay();

    // Consultas
    SoilState getSoilState() const { return soilState; }
    bool hasCrop() const { return currentCrop.has_value(); }
    Crop* getCrop();
    const Crop* getCrop() const;

    bool needsWater() const;
};