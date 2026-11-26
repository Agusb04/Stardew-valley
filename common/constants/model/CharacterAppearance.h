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

namespace CharacterPresets {
// Sprite indices of the commemorative preset: light base skin, bald, black shirt,
// red pants, no hat and dark glasses. Appearance already travels in snapshots and saves.
inline constexpr CharacterAppearance INDIO_SOLARI{0, 0, 0, 85, 15, 0, 16};

constexpr bool isIndioSolari(const CharacterAppearance& appearance) {
    return appearance.skinIndex == INDIO_SOLARI.skinIndex &&
           appearance.hairIndex == INDIO_SOLARI.hairIndex &&
           appearance.shirtIndex == INDIO_SOLARI.shirtIndex &&
           appearance.pantsIndex == INDIO_SOLARI.pantsIndex &&
           appearance.hatIndex == INDIO_SOLARI.hatIndex &&
           appearance.accessoryIndex == INDIO_SOLARI.accessoryIndex;
}
}  // namespace CharacterPresets

#endif  // CHARACTER_APPEARANCE_H
