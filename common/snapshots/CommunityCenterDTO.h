#ifndef COMMUNITY_CENTER_DTO_H
#define COMMUNITY_CENTER_DTO_H

#include <cstdint>
#include <vector>

struct BundleRequirementDTO {
    uint16_t itemId{0};
    uint8_t required{0};
    uint8_t donated{0};
    uint8_t minimumQuality{0};

    bool operator==(const BundleRequirementDTO&) const = default;
};

struct BundleProgressDTO {
    uint8_t id{0};
    bool completed{false};
    uint32_t progress{0};
    uint32_t required{0};
    std::vector<BundleRequirementDTO> requirements{};

    bool operator==(const BundleProgressDTO&) const = default;
};

struct CommunityCenterDTO {
    std::vector<BundleProgressDTO> bundles;
    bool allCompleted{false};
};

#endif  // COMMUNITY_CENTER_DTO_H
