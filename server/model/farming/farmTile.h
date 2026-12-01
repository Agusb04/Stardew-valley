#pragma once

#include <cstdint>
#include <optional>
#include <unordered_map>

#include "common/config/game_config.h"
#include "common/constants/model/Position.h"
#include "server/constants/model/SoilState.h"
#include "server/model/farming/crop.h"

// Resultado de cosechar. Con esto quien vende calcula el precio:
// prices.<cultivo>.sell * getQualityMultiplier(quality)
struct HarvestResult {
    CropSpecies species;
    QualityLevel quality;
};

class FarmTile {
private:
    Position position;

    SoilState soilState{SoilState::UNTILLED};
    std::optional<Crop> currentCrop{std::nullopt};

public:
    FarmTile(float x, float y);

    bool till();
    bool plantCrop(uint16_t cropId, CropSpecies species, const CropConfig& config);
    bool water();
    std::optional<HarvestResult> harvest(float luckFactor, const QualityConfig& quality);

    void updateHourlyTick();
    void advanceDay();

    SoilState getSoilState() const { return soilState; }
    bool hasCrop() const { return currentCrop.has_value(); }

    const Crop* getCrop() const;

    const Position& getPosition() const { return position; }

    bool needsWater() const;
    bool isWatered() const { return currentCrop.has_value() && currentCrop->isWateredToday(); }

    // Persistencia
    TileSave toSave() const;
    void restore(const TileSave& save,
                 const std::unordered_map<CropSpecies, CropConfig>& cropConfigs);
};
