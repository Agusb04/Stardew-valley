#pragma once

#include <cstdint>

#include "common/constants/model/CheatCode.h"

class CommunityCenterService;
class Farm;
class GameWorld;

// Cheats pedidos por el enunciado. Todas las acciones se aplican en el servidor.
class CheatService {
private:
    GameWorld& world;
    CommunityCenterService& community;
    Farm& farm;

public:
    CheatService(GameWorld& world, CommunityCenterService& community, Farm& farm);

    void apply(uint16_t playerId, CheatCode code, uint8_t bundle, int32_t amount);
};
