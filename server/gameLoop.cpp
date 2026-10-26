#include "server/gameLoop.h"

#include <chrono>
#include <thread>

namespace {
constexpr auto TICK_DURATION = std::chrono::milliseconds(16);
}

GameLoop::GameLoop(Lobby& lobby): lobby(lobby) {}

void GameLoop::run() {
    auto previousTick = std::chrono::steady_clock::now();

    while (should_keep_running()) {
        const auto tickStart = std::chrono::steady_clock::now();
        const std::chrono::duration<float> elapsed = tickStart - previousTick;
        previousTick = tickStart;

        lobby.updateTick(elapsed.count());

        std::this_thread::sleep_until(tickStart + TICK_DURATION);
    }
}
