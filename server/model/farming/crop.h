#pragma once

#include <cstdint>
#include <optional>

#include "common/config/game_config.h"
#include "common/constants/model/CropState.h"
#include "server/constants/model/cropTypes.h"
#include "server/contracts/persistence/SaveData.h"

class Crop {
private:
    uint16_t id;
    CropSpecies species;
    CropState state{CropState::SEEDED};

    uint8_t requiredWaterPerDay;
    uint8_t minWaterPerDay;
    uint8_t requiredGrowthDays;
    std::optional<uint8_t> regrowthDays;  // Sin valor = una sola cosecha

    uint8_t currentWaterToday{0};
    uint8_t currentGrowthDays{0};
    uint16_t hoursWaitingForWater{0};
    uint16_t hoursWaitingForHarvest{0};

    QualityLevel calculateFinalQuality(float luckFactor, const QualityConfig& quality) const;

public:
    Crop(uint16_t id, CropSpecies species, const CropConfig& config);


    bool water();

    // Devuelve la calidad de la cosecha, o nullopt si todavía no está lista.
    // El precio lo calcula quien vende: precio base (prices) * getQualityMultiplier(calidad).
    std::optional<QualityLevel> harvest(float luckFactor, const QualityConfig& quality);

    void updateHourlyTick();
    void advanceDay();


    uint16_t getId() const { return id; }
    CropSpecies getSpecies() const { return species; }
    CropState getState() const { return state; }
    bool needsWater() const;
    bool isWateredToday() const { return currentWaterToday > 0; }
    bool isReadyForHarvest() const;
    bool metWaterRequirements() const;

    // Persistencia: los requisitos (agua, días) salen de la config, se guarda solo el progreso.
    CropSave toSave() const;
    void restoreProgress(const CropSave& save);
};
