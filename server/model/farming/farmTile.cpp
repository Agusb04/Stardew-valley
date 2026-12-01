#include "server/model/farming/farmTile.h"

#include <unordered_map>

#include "server/contracts/persistence/SaveError.h"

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

TileSave FarmTile::toSave() const {
    TileSave save;
    save.x = position.x;
    save.y = position.y;
    save.soil = static_cast<uint8_t>(soilState);
    if (currentCrop.has_value()) {
        save.crop = currentCrop->toSave();
    }
    return save;
}

void FarmTile::restore(const TileSave& save,
                       const std::unordered_map<CropSpecies, CropConfig>& cropConfigs) {
    if (save.soil > static_cast<uint8_t>(SoilState::TILLED)) {
        throw SaveError("Guardado inválido: estado de tierra desconocido");
    }
    soilState = static_cast<SoilState>(save.soil);
    currentCrop.reset();
    if (!save.crop.has_value()) {
        return;
    }
    const auto species = static_cast<CropSpecies>(save.crop->species);
    const auto configIt = cropConfigs.find(species);
    if (configIt == cropConfigs.end()) {
        throw SaveError("Guardado inválido: especie de cultivo desconocida");
    }
    currentCrop.emplace(save.crop->id, species, configIt->second);
    currentCrop->restoreProgress(*save.crop);
}
