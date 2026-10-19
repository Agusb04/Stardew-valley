#pragma once

#include <cstdint>

enum class CropSpecies : uint8_t {
    STRAWBERRY,   // Frutilla: 2 riegos/día, 4 días inicio (+2 días multicosecha), 25 oro
    GREEN_ONION,  // Cebolla de verdeo: 3 riegos/día, 2 días inicio, 12 oro
    POTATO,       // Papa: 2 riegos/día (tolera saltear), 3 días inicio, 18 oro
    PUMPKIN       // Calabaza: 1 riego/día, 7 días inicio, 50 oro
};

enum class QualityLevel : uint8_t {
    BASE = 0,        // Multiplicador 1.0x
    GOOD = 1,        // Multiplicador 1.25x (Plateado)
    EXCELLENT = 2,   // Multiplicador 2.0x (Dorado)
    INCREDIBLE = 3,  // Multiplicador 4.0x (Violeta)
    PERFECT = 4      // Multiplicador 8.0x (Contorno Blanco)
};

inline float get_quality_multiplier(QualityLevel quality) {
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