#ifndef CROP_STATE_H
#define CROP_STATE_H
#include <cstdint>

enum class CropState : uint8_t { SEEDED, GROWING, READY_TO_HARVEST, WITHERED };
#endif
