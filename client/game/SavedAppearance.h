#ifndef SAVED_APPEARANCE_H
#define SAVED_APPEARANCE_H
#pragma once

#include <optional>

#include "common/constants/model/CharacterAppearance.h"


namespace SavedAppearance {

inline bool isBlank(const CharacterAppearance& appearance) {
    return appearance.skinIndex == 0 && appearance.hairIndex == 0 &&
           appearance.hairColorIndex == 0 && appearance.shirtIndex == 0 &&
           appearance.pantsIndex == 0 && appearance.hatIndex == 0 && appearance.accessoryIndex == 0;
}

inline bool shouldOverride(const CharacterAppearance& serverAppearance,
                           const std::optional<CharacterAppearance>& savedAppearance) {
    if (!savedAppearance.has_value()) {
        return false;
    }
    return !isBlank(*savedAppearance) || isBlank(serverAppearance);
}

}  // namespace SavedAppearance

#endif  // SAVED_APPEARANCE_H
