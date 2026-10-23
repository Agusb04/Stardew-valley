#include "server/model/farming/crop.h"

#include <algorithm>
#include <cmath>

Crop::Crop(uint16_t id, CropSpecies species): id(id), species(species) {
    configureSpeciesAttributes();
}

void Crop::configureSpeciesAttributes() {
    switch (species) {
        case CropSpecies::STRAWBERRY:
            requiredWaterPerDay = 2;
            requiredGrowthDays = 4;
            basePrice = 25;
            isMultiHarvest = true;
            break;
        case CropSpecies::GREEN_ONION:
            requiredWaterPerDay = 3;
            requiredGrowthDays = 2;
            basePrice = 12;
            break;
        case CropSpecies::POTATO:
            requiredWaterPerDay = 2;
            requiredGrowthDays = 3;
            basePrice = 18;
            break;
        case CropSpecies::PUMPKIN:
            requiredWaterPerDay = 1;
            requiredGrowthDays = 7;
            basePrice = 50;
            break;
    }
}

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
    if (species == CropSpecies::POTATO) {
        return currentWaterToday >= 1;
    }
    return currentWaterToday >= requiredWaterPerDay;
}


void Crop::advanceDay() {
    if (state == CropState::WITHERED)
        return;

    if (metWaterRequirements()) {
        if (state == CropState::SEEDED || state == CropState::GROWING) {
            currentGrowthDays++;
            if (currentGrowthDays >= requiredGrowthDays) {
                state = CropState::READY_TO_HARVEST;
            } else {
                state = CropState::GROWING;
            }
        }
    } else {
        // Si no cumplió los riegos mínimos del día, se marchita
        state = CropState::WITHERED;
    }

    currentWaterToday = 0;
}

QualityLevel Crop::calculateFinalQuality(float luckFactor) {
    // Puntaje base de 100 puntos
    float score = 100.0f;

    // Penalización por lentitud en riego y cosecha
    score -= (hoursWaitingForWater * 1.5f);
    score -= (hoursWaitingForHarvest * 2.0f);

    score += luckFactor;

    if (score >= 95.0f)
        return QualityLevel::PERFECT;
    if (score >= 80.0f)
        return QualityLevel::INCREDIBLE;
    if (score >= 65.0f)
        return QualityLevel::EXCELLENT;
    if (score >= 50.0f)
        return QualityLevel::GOOD;
    return QualityLevel::BASE;
}

bool Crop::harvest(uint32_t& outSellPrice, QualityLevel& outQuality, float luckFactor) {
    if (!isReadyForHarvest()) {
        return false;
    }

    outQuality = calculateFinalQuality(luckFactor);
    outSellPrice = static_cast<uint32_t>(basePrice * getQualityMultiplier(outQuality));
    if (isMultiHarvest) {
        state = CropState::GROWING;
        currentGrowthDays = requiredGrowthDays - 2;
        hoursWaitingForHarvest = 0;
    } else {
        state = CropState::WITHERED;
    }

    return true;
}