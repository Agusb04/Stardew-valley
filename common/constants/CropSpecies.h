#ifndef CROP_SPECIES_H
#define CROP_SPECIES_H
#include <cstdint>

enum class CropSpecies : uint8_t {
    STRAWBERRY,   // Frutilla: 2 riegos/día, 4 días inicio (+2 días multicosecha), 25 oro
    GREEN_ONION,  // Cebolla de verdeo: 3 riegos/día, 2 días inicio, 12 oro
    POTATO,       // Papa: 2 riegos/día (tolera saltear), 3 días inicio, 18 oro
    PUMPKIN       // Calabaza: 1 riego/día, 7 días inicio, 50 oro
};
#endif
