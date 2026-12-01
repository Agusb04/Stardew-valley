#ifndef PLAYER_RULES_H
#define PLAYER_RULES_H
#pragma once

#include "common/constants/model/PlayerState.h"
#include "common/snapshots/PlayerDTO.h"

namespace PlayerRules {

inline bool isUnconscious(const PlayerDTO& player) {
    return static_cast<PlayerState>(player.state) == PlayerState::UNCONSCIOUS || player.hp == 0 ||
           player.energy == 0;
}

}  // namespace PlayerRules

#endif  // PLAYER_RULES_H
