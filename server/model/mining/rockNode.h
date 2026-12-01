#pragma once

#include <algorithm>
#include <cstdint>
#include <random>

#include "common/config/game_config.h"
#include "common/constants/model/Position.h"
#include "server/model/mining/rockTypes.h"

class RockNode {
private:
    uint16_t id;
    MineralType mineral;

    Position position{0.0f, 0.0f};

    float requiredHits;
    float breakProbability;
    float orcHordeProbability;

    float currentHits{0.0f};
    bool isMined{false};

public:
    RockNode(uint16_t id, MineralType mineral, Position position, const MaterialConfig& config);


    MiningResult hit(float playerEffectiveness, std::mt19937& rng);

    uint16_t getId() const { return id; }
    MineralType getMineralType() const { return mineral; }
    Position getPosition() const { return position; }
    bool getIsMined() const { return isMined; }
    float getDamageProgress() const {
        return requiredHits > 0.0F ? std::min(1.0F, currentHits / requiredHits) : 0.0F;
    }
    // Etapa del sprite (0..stages-1) según los golpes dados, no según un número fijo de golpes.
    uint8_t getVisualStage(uint8_t stages) const {
        if (isMined || stages == 0) {
            return 0;
        }
        return static_cast<uint8_t>(std::min<int>(static_cast<int>(currentHits), stages - 1));
    }
};
