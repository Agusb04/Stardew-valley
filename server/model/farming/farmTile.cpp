#include "server/model/farming/farmTile.h"

FarmTile::FarmTile(uint16_t x, uint16_t y): tileX(x), tileY(y) {}

bool FarmTile::till() {
    if (soilState == SoilState::UNTILLED) {
        soilState = SoilState::TILLED;
        return true;
    }
    return false;
}

bool FarmTile::plantCrop(uint16_t cropId, CropSpecies species) {
    // Regla de enunciado: Suelo no tratado no puede ser cultivado
    if (soilState != SoilState::TILLED || currentCrop.has_value()) {
        return false;
    }

    currentCrop.emplace(cropId, species);
    return true;
}

bool FarmTile::water() {
    if (currentCrop.has_value()) {
        return currentCrop->water();
    }
    return false;
}

void FarmTile::advanceDay() {
    if (currentCrop.has_value()) {
        currentCrop->advanceDay();


        if (currentCrop->getState() == CropState::WITHERED) {
            currentCrop.reset();
        }
    }
}

Crop* FarmTile::getCrop() { return currentCrop.has_value() ? &(*currentCrop) : nullptr; }

const Crop* FarmTile::getCrop() const {
    return currentCrop.has_value() ? &(*currentCrop) : nullptr;
}

bool FarmTile::needsWater() const {
    if (currentCrop.has_value()) {
        return currentCrop->needsWater();
    }
    return false;
}