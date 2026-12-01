#ifndef GAME_STATE_H
#define GAME_STATE_H

#include <cstdint>

enum class GameState : uint8_t { ACTIVE, DAY_ENDING, PAUSED, FINISHED };

#endif
