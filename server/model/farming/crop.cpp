#include "server/model/farming/crop.h"

#include "server/contracts/persistence/SaveError.h"

Crop::Crop(uint16_t id, CropSpecies species, const CropConfig& config):
        id(id),
        species(species),
        requiredWaterPerDay(config.required_water_per_day),
        minWaterPerDay(config.min_water_per_day),
        requiredGrowthDays(config.growth_days),
        regrowthDays(config.regrowth_days) {}

bool Crop::needsWater() const {
    return (state == CropState::SEEDED || state == CropState::GROWING) &&
           (currentWaterToday < requiredWaterPerDay);
}

bool Crop::water() {
    if (needsWater()) {
        currentWaterToday++;
        return true;
    }
    return false;
}

void Crop::updateHourlyTick() {
    if (needsWater()) {
        hoursWaitingForWater++;
    } else if (state == CropState::READY_TO_HARVEST) {
        hoursWaitingForHarvest++;
    }
}

bool Crop::isReadyForHarvest() const { return state == CropState::READY_TO_HARVEST; }

bool Crop::metWaterRequirements() const {
    if (state == CropState::WITHERED) {
        return false;
    }
    return currentWaterToday >= minWaterPerDay;
}

void Crop::advanceDay() {
    if (state == CropState::SEEDED || state == CropState::GROWING) {
        if (metWaterRequirements()) {
            currentGrowthDays++;
            state = (currentGrowthDays >= requiredGrowthDays) ? CropState::READY_TO_HARVEST :
                                                                CropState::GROWING;
        }
        // Como en Stardew Valley, un cultivo sin suficiente riego no muere:
        // simplemente no avanza su crecimiento durante ese día. La demora ya
        // queda reflejada en hoursWaitingForWater para calcular la calidad.
    }

    currentWaterToday = 0;
}

QualityLevel Crop::calculateFinalQuality(float luckFactor, const QualityConfig& quality) const {
    float score = 100.0f;

    score -= static_cast<float>(hoursWaitingForWater) * quality.water_penalty_per_hour;
    score -= static_cast<float>(hoursWaitingForHarvest) * quality.harvest_penalty_per_hour;

    score += luckFactor;

    if (score >= quality.perfect_min_score)
        return QualityLevel::PERFECT;
    if (score >= quality.incredible_min_score)
        return QualityLevel::INCREDIBLE;
    if (score >= quality.excellent_min_score)
        return QualityLevel::EXCELLENT;
    if (score >= quality.good_min_score)
        return QualityLevel::GOOD;
    return QualityLevel::BASE;
}

std::optional<QualityLevel> Crop::harvest(float luckFactor, const QualityConfig& quality) {
    if (!isReadyForHarvest()) {
        return std::nullopt;
    }

    const QualityLevel level = calculateFinalQuality(luckFactor, quality);

    hoursWaitingForWater = 0;
    hoursWaitingForHarvest = 0;

    if (regrowthDays.has_value()) {
        // Multicosecha: vuelve a crecer y solo le faltan regrowthDays días
        state = CropState::GROWING;
        currentGrowthDays = static_cast<uint8_t>(requiredGrowthDays - *regrowthDays);
    } else {
        state = CropState::WITHERED;
    }

    return level;
}

CropSave Crop::toSave() const {
    CropSave save;
    save.id = id;
    save.species = static_cast<uint8_t>(species);
    save.state = static_cast<uint8_t>(state);
    save.currentWaterToday = currentWaterToday;
    save.currentGrowthDays = currentGrowthDays;
    save.hoursWaitingForWater = hoursWaitingForWater;
    save.hoursWaitingForHarvest = hoursWaitingForHarvest;
    return save;
}

void Crop::restoreProgress(const CropSave& save) {
    if (save.state > static_cast<uint8_t>(CropState::WITHERED)) {
        throw SaveError("Guardado inválido: estado de cultivo desconocido");
    }
    state = static_cast<CropState>(save.state);
    currentWaterToday = save.currentWaterToday;
    currentGrowthDays = save.currentGrowthDays;
    hoursWaitingForWater = save.hoursWaitingForWater;
    hoursWaitingForHarvest = save.hoursWaitingForHarvest;
}
