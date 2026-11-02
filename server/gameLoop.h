#ifndef GAME_LOOP_H
#define GAME_LOOP_H

#include <memory>

#include "common/commands/GameCommand.h"
#include "common/queue.h"
#include "common/thread.h"
#include "server/lobby/Lobby.h"

class ClientRegistry;

class GameLoop final: public Thread {
private:
    Lobby& lobby;
    Queue<std::unique_ptr<GameCommand>>& commandQueue;
    ClientRegistry& clientRegistry;

    bool processPendingCommands();
    void sendSnapshots();

public:
    GameLoop(Lobby& lobby, Queue<std::unique_ptr<GameCommand>>& commandQueue,
             ClientRegistry& clientRegistry);

    void run() override;
    GameLoop(const GameLoop&) = delete;
    GameLoop& operator=(const GameLoop&) = delete;
    GameLoop(GameLoop&&) = delete;
    GameLoop& operator=(GameLoop&&) = delete;
};

#endif
