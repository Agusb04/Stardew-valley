#ifndef BUNDLE_ID_H
#define BUNDLE_ID_H

#include <cstdint>

enum class BundleId : uint8_t {
    CROPS,
    METALS,
    ANIMAL_PRODUCTS,
    COMBAT,
    MONEY,
};

inline constexpr uint8_t BUNDLE_COUNT = 5;

#endif  // BUNDLE_ID_H
