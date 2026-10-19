#ifndef QUALITY_LEVEL_H
#define QUALITY_LEVEL_H
#include <cstdint>

enum class QualityLevel : uint8_t {
    BASE = 0,        // Multiplicador 1.0x
    GOOD = 1,        // Multiplicador 1.25x (Plateado)
    EXCELLENT = 2,   // Multiplicador 2.0x (Dorado)
    INCREDIBLE = 3,  // Multiplicador 4.0x (Violeta)
    PERFECT = 4      // Multiplicador 8.0x (Contorno Blanco)
};
#endif
