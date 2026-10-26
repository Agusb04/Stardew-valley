#ifndef GAME_LOOP_H
#define GAME_LOOP_H

#include "common/thread.h"
#include "server/lobby/Lobby.h"

class GameLoop final: public Thread {
private:
    Lobby& lobby;

public:
    explicit GameLoop(Lobby& lobby);

    void run() override;
};

#endif
