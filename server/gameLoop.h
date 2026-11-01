#ifndef GAME_LOOP_H
#define GAME_LOOP_H

#include <memory>

#include "common/commands/GameCommand.h"
#include "common/queue.h"
#include "common/thread.h"
#include "server/model/gameWorld.h"

class GameLoop final: public Thread {
private:
    GameWorld& gameWorld;
    Queue<std::unique_ptr<GameCommand>>& commandQueue;

    bool processPendingCommands();

public:
    GameLoop(GameWorld& gameWorld, Queue<std::unique_ptr<GameCommand>>& commandQueue);

    void run() override;
    GameLoop(const GameLoop&) = delete;
    GameLoop& operator=(const GameLoop&) = delete;
    GameLoop(GameLoop&&) = delete;
    GameLoop& operator=(GameLoop&&) = delete;
};

#endif
