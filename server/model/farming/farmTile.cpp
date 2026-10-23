#include "server/model/farming/farmTile.h"

FarmTile::FarmTile(float x, float y): position({x, y}) {}

bool FarmTile::till() {
    if (soilState == SoilState::UNTILLED) {
        soilState = SoilState::TILLED;
        return true;
    }
    return false;
}

bool FarmTile::plantCrop(uint16_t cropId, CropSpecies species) {
    // Regla de enunciado: Suelo no tratado no puede ser cultivado
    if (soilState != SoilState::TILLED || hasCrop()) {
        return false;
    }
    currentCrop.emplace(cropId, species);
    return true;
}

bool FarmTile::water() {
    if (hasCrop()) {
        return currentCrop->water();
    }
    return false;
}

void FarmTile::advanceDay() {
    if (hasCrop()) {
        currentCrop->advanceDay();
        if (currentCrop->getState() == CropState::WITHERED) {
            currentCrop.reset();
        }
    }
}


bool FarmTile::needsWater() const {
    if (hasCrop()) {
        return currentCrop->needsWater();
    }
    return false;
}