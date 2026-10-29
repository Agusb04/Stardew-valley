#include "server/model/farming/farmTile.h"

FarmTile::FarmTile(float x, float y): position({x, y}) {}

bool FarmTile::till() {
    if (soilState == SoilState::UNTILLED) {
        soilState = SoilState::TILLED;
        return true;
    }
    return false;
}

bool FarmTile::plantCrop(uint16_t cropId, CropSpecies species, const CropConfig& config) {
    if (soilState != SoilState::TILLED || hasCrop()) {
        return false;
    }
    currentCrop.emplace(cropId, species, config);
    return true;
}

bool FarmTile::water() {
    if (hasCrop()) {
        return currentCrop->water();
    }
    return false;
}

std::optional<HarvestResult> FarmTile::harvest(float luckFactor, const QualityConfig& quality) {
    if (!hasCrop()) {
        return std::nullopt;
    }

    const CropSpecies species = currentCrop->getSpecies();
    const std::optional<QualityLevel> level = currentCrop->harvest(luckFactor, quality);
    if (!level.has_value()) {
        return std::nullopt;
    }

    if (currentCrop->getState() == CropState::WITHERED) {
        currentCrop.reset();
    }

    return HarvestResult{species, *level};
}

void FarmTile::updateHourlyTick() {
    if (hasCrop()) {
        currentCrop->updateHourlyTick();
    }
}

void FarmTile::advanceDay() {
    if (hasCrop()) {
        currentCrop->advanceDay();
        if (currentCrop->getState() == CropState::WITHERED) {
            currentCrop.reset();
        }
    }
}

const Crop* FarmTile::getCrop() const { return hasCrop() ? &(*currentCrop) : nullptr; }

bool FarmTile::needsWater() const {
    if (hasCrop()) {
        return currentCrop->needsWater();
    }
    return false;
}
