#ifndef COMMUNITY_CENTER_DTO_H
#define COMMUNITY_CENTER_DTO_H

#include <cstdint>
#include <vector>

struct BundleProgressDTO {
    uint8_t id{0};
    bool completed{false};
    uint32_t progress{0};
    uint32_t required{0};
};

struct CommunityCenterDTO {
    std::vector<BundleProgressDTO> bundles;
    bool allCompleted{false};
};

#endif  // COMMUNITY_CENTER_DTO_H
