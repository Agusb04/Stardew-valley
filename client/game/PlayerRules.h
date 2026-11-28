#ifndef PLAYER_RULES_H
#define PLAYER_RULES_H
#pragma once

#include "common/constants/model/PlayerState.h"
#include "common/snapshots/PlayerDTO.h"

// El DTO prioriza estados transitorios (atacar, minar...) sobre el vital: para saber
// si el jugador cayó hay que mirar también vida y energía.
namespace PlayerRules {

inline bool isUnconscious(const PlayerDTO& player) {
    return static_cast<PlayerState>(player.state) == PlayerState::UNCONSCIOUS || player.hp == 0 ||
           player.energy == 0;
}

}  // namespace PlayerRules

#endif  // PLAYER_RULES_H
