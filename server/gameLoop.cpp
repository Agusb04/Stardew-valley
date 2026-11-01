#include "server/gameLoop.h"

#include <chrono>
#include <memory>
#include <thread>

namespace {
constexpr auto TICK_DURATION = std::chrono::milliseconds(16);
}


GameLoop::GameLoop(GameWorld& gameWorld, Queue<std::unique_ptr<GameCommand>>& commandQueue):
        gameWorld(gameWorld), commandQueue(commandQueue) {}
bool GameLoop::processPendingCommands() {
    std::unique_ptr<GameCommand> command;

    try {
        while (commandQueue.try_pop(command)) {
            if (command) {
                gameWorld.executeGameCommand(command->getClientId(), *command);
            }
        }
    } catch (const ClosedQueue&) {
        return false;
    }

    return true;
}

void GameLoop::run() {
    auto previousTick = std::chrono::steady_clock::now();

    while (should_keep_running()) {
        const auto tickStart = std::chrono::steady_clock::now();
        const std::chrono::duration<float> elapsed = tickStart - previousTick;
        previousTick = tickStart;

        if (!processPendingCommands()) {
            break;
        }

        gameWorld.updateTick(elapsed.count());

        std::this_thread::sleep_until(tickStart + TICK_DURATION);
    }
}
