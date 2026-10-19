#pragma once

#include <cstdint>

#include "server/model/mining/rockTypes.h"

class RockNode {
private:
    uint16_t id;
    MineralType mineral;

    float posX{0.0f};
    float posY{0.0f};

    uint8_t requiredHits{1};
    uint8_t currentHits{0};
    bool isMined{false};

    void configureNodeAttributes();

public:
    RockNode(uint16_t id, MineralType mineral, float x, float y);

    // Acción de picar con el Pico
    MiningResult hit(float playerEffectiveness);

    // Getters
    uint16_t getId() const { return id; }
    MineralType getMineralType() const { return mineral; }
    float getPosX() const { return posX; }
    float getPosY() const { return posY; }
    bool getIsMined() const { return isMined; }
};