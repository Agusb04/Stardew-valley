#include "server/gameLoop.h"

#include <chrono>
#include <memory>
#include <thread>
#include <utility>
#include <vector>

#include "server/network/ClientRegistry.h"
#include "server/network/SenderMessages/SnapshotMessage.h"

namespace {
constexpr auto TICK_DURATION = std::chrono::milliseconds(16);
}


GameLoop::GameLoop(Lobby& lobby, Queue<std::unique_ptr<GameCommand>>& commandQueue,
                   ClientRegistry& clientRegistry):
        lobby(lobby), commandQueue(commandQueue), clientRegistry(clientRegistry) {}

bool GameLoop::processPendingCommands() {
    std::unique_ptr<GameCommand> command;

    try {
        while (commandQueue.try_pop(command)) {
            if (command) {
                lobby.executeGameCommand(command->getClientId(), *command);
            }
        }
    } catch (const ClosedQueue&) {
        return false;
    }

    return true;
}

void GameLoop::sendSnapshots() {
    auto snapshots = lobby.makeSnapshots();
    for (auto& entry: snapshots) {
        clientRegistry.send(entry.first,
                            std::make_unique<SnapshotMessage>(std::move(entry.second)));
    }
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

        lobby.updateTick(elapsed.count());
        sendSnapshots();

        std::this_thread::sleep_until(tickStart + TICK_DURATION);
    }
}
