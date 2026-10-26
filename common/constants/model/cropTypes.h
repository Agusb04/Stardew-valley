#pragma once

#include <cstdint>

#include "common/constants/model/CropSpecies.h"
#include "common/constants/model/QualityLevel.h"

inline float getQualityMultiplier(QualityLevel quality) {
    switch (quality) {
        case QualityLevel::GOOD:
            return 1.25f;
        case QualityLevel::EXCELLENT:
            return 2.00f;
        case QualityLevel::INCREDIBLE:
            return 4.00f;
        case QualityLevel::PERFECT:
            return 8.00f;
        case QualityLevel::BASE:
        default:
            return 1.00f;
    }
}
