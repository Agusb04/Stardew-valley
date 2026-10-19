#include "server/model/farming/crop.h"

#include <algorithm>
#include <cmath>

Crop::Crop(uint16_t id, CropSpecies species): id(id), species(species) {
    configure_species_attributes();
}

void Crop::configure_species_attributes() {
    switch (species) {
        case CropSpecies::STRAWBERRY:
            required_water_per_day = 2;
            required_growth_days = 4;
            base_price = 25;
            is_multi_harvest = true;
            break;
        case CropSpecies::GREEN_ONION:
            required_water_per_day = 3;
            required_growth_days = 2;
            base_price = 12;
            break;
        case CropSpecies::POTATO:
            required_water_per_day = 2;
            required_growth_days = 3;
            base_price = 18;
            break;
        case CropSpecies::PUMPKIN:
            required_water_per_day = 1;
            required_growth_days = 7;
            base_price = 50;
            break;
    }
}

bool Crop::needs_water() const {
    return (state == CropState::SEEDED || state == CropState::GROWING) &&
           (current_water_today < required_water_per_day);
}

bool Crop::water() {
    if (needs_water()) {
        current_water_today++;
        return true;
    }
    return false;
}

void Crop::update_hourly_tick() {
    if (needs_water()) {
        hours_waiting_for_water++;
    } else if (state == CropState::READY_TO_HARVEST) {
        hours_waiting_for_harvest++;
    }
}

void Crop::advance_day() {
    if (state == CropState::WITHERED)
        return;

    bool met_water_requirements = (current_water_today >= required_water_per_day);

    if (!met_water_requirements && species == CropSpecies::POTATO && current_water_today >= 1) {
        met_water_requirements = true;
    }

    if (met_water_requirements) {
        if (state == CropState::SEEDED || state == CropState::GROWING) {
            current_growth_days++;
            if (current_growth_days >= required_growth_days) {
                state = CropState::READY_TO_HARVEST;
            } else {
                state = CropState::GROWING;
            }
        }
    } else {
        // Si no cumplió los riegos mínimos del día, se marchita
        state = CropState::WITHERED;
    }

    current_water_today = 0;
}

QualityLevel Crop::calculate_final_quality(float luck_factor) {
    // Puntaje base de 100 puntos
    float score = 100.0f;

    // Penalización por lentitud en riego y cosecha
    score -= (hours_waiting_for_water * 1.5f);
    score -= (hours_waiting_for_harvest * 2.0f);

    score += luck_factor;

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

bool Crop::harvest(uint32_t& out_sell_price, QualityLevel& out_quality, float luck_factor) {
    if (state != CropState::READY_TO_HARVEST) {
        return false;
    }

    out_quality = calculate_final_quality(luck_factor);
    out_sell_price = static_cast<uint32_t>(base_price * get_quality_multiplier(out_quality));

    if (is_multi_harvest) {
        state = CropState::GROWING;
        current_growth_days = required_growth_days - 2;
        hours_waiting_for_harvest = 0;
    } else {
        state = CropState::WITHERED;
    }

    return true;
}