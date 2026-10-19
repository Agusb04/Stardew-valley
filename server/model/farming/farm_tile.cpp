#include "server/model/farming/farm_tile.h"

FarmTile::FarmTile(uint16_t x, uint16_t y): tile_x(x), tile_y(y) {}

bool FarmTile::till() {
    if (soil_state == SoilState::UNTILLED) {
        soil_state = SoilState::TILLED;
        return true;
    }
    return false;
}

bool FarmTile::plant_crop(uint16_t crop_id, CropSpecies species) {
    // Regla de enunciado: Suelo no tratado no puede ser cultivado
    if (soil_state != SoilState::TILLED || current_crop.has_value()) {
        return false;
    }

    current_crop.emplace(crop_id, species);
    return true;
}

bool FarmTile::water() {
    if (current_crop.has_value()) {
        return current_crop->water();
    }
    return false;
}

void FarmTile::advance_day() {
    if (current_crop.has_value()) {
        current_crop->advance_day();


        if (current_crop->get_state() == CropState::WITHERED) {
            current_crop.reset();
        }
    }
}

Crop* FarmTile::get_crop() { return current_crop.has_value() ? &(*current_crop) : nullptr; }

const Crop* FarmTile::get_crop() const {
    return current_crop.has_value() ? &(*current_crop) : nullptr;
}

bool FarmTile::needs_water() const {
    if (current_crop.has_value()) {
        return current_crop->needs_water();
    }
    return false;
}