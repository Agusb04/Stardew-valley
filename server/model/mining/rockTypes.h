#pragma once

#include "common/constants/model/MineralType.h"

struct MiningResult {
    bool success{false};
    bool destroyed{false};
    bool triggeredOrcHorde{false};
    MineralType mineral{MineralType::COAL};
};
