#pragma once

#include <cstdint>

#include "common/constants/model/Position.h"
#include "server/model/mining/rockTypes.h"

class RockNode {
private:
    uint16_t id;
    MineralType mineral;

    Position position{0.0f, 0.0f};

    uint8_t requiredHits{1};
    uint8_t currentHits{0};
    bool isMined{false};

    void configureNodeAttributes();

public:
    RockNode(uint16_t id, MineralType mineral, Position position);

    // Acción de picar con el Pico
    MiningResult hit(float playerEffectiveness);

    // Getters
    uint16_t getId() const { return id; }
    MineralType getMineralType() const { return mineral; }
    Position getPosition() const { return position; }
    bool getIsMined() const { return isMined; }
};