#ifndef CHARACTER_APPEARANCE_H
#define CHARACTER_APPEARANCE_H

#include <cstdint>

struct CharacterAppearance {
    uint8_t skinIndex{0};
    uint8_t hairIndex{0};
    uint8_t hairColorIndex{0};
    uint8_t shirtIndex{0};
    uint8_t pantsIndex{0};
    uint8_t hatIndex{0};
    uint8_t accessoryIndex{0};
};

#endif  // CHARACTER_APPEARANCE_H
