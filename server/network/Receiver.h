#ifndef RECEIVER_H
#define RECEIVER_H

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>

#include "common/commands/GameCommand.h"
#include "common/commands/GameCommandFactory.h"
#include "common/networking/socket.h"
#include "common/protocolo/protocol.h"
#include "common/queue.h"
#include "common/thread.h"
#include "server/gameLoop.h"
#include "server/network/NetworkLimits.h"
#include "server/network/RateLimiter.h"
#include "server/network/SenderMessages/OutGoingMessages.h"
#include "server/protocol/ServerProtocol.h"

class Lobby;
class LobbyCommandFactory;

class Receiver: public Thread {
private:
    std::shared_ptr<OutgoingQueue> outgoingQueue;
    const GameCommandFactory& gameFactory;
    const LobbyCommandFactory& lobbyFactory;
    Lobby& lobby;
    uint16_t clientId;
    ServerProtocol& protocol;
    std::function<void()> onFinished;
    std::atomic<GameLoop*> activeGameLoop{nullptr};
    RateLimiter rateLimiter{NetworkLimits::COMMAND_BURST, NetworkLimits::COMMANDS_PER_SECOND};

public:
    Receiver(ServerProtocol& protocol, std::shared_ptr<OutgoingQueue> outgoingQueue,
             const GameCommandFactory& gameFactory, const LobbyCommandFactory& lobbyFactory,
             Lobby& lobby, uint16_t clientId, std::function<void()> onFinished);

    GameLoop* getGameLoop() const { return activeGameLoop.load(); }
    void run() override;
};

#endif
