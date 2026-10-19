#pragma once

#include <cstdint>
#include <optional>

#include "server/model/farming/crop.h"

enum class SoilState : uint8_t { UNTILLED, TILLED };

class FarmTile {
private:
    uint16_t tile_x;
    uint16_t tile_y;

    SoilState soil_state{SoilState::UNTILLED};
    std::optional<Crop> current_crop{std::nullopt};

public:
    FarmTile(uint16_t x, uint16_t y);

    // Acciones de la tierra
    bool till();                                             // Acción de la Pala
    bool plant_crop(uint16_t crop_id, CropSpecies species);  // Acción de sembrar
    bool water();                                            // Acción de la Regadera

    // Transición de día
    void advance_day();

    // Consultas
    SoilState get_soil_state() const { return soil_state; }
    bool has_crop() const { return current_crop.has_value(); }
    Crop* get_crop();
    const Crop* get_crop() const;

    bool needs_water() const;
};