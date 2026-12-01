#include "Receiver.h"

#include <iostream>
#include <memory>
#include <utility>

#include "common/GameOperation.h"
#include "common/constants/lobby/LobbyOperation.h"
#include "server/lobby/Lobby.h"
#include "server/lobby/commands/LobbyCommandFactory.h"
#include "server/network/SenderMessages/LobbyResponseMessage.h"

Receiver::Receiver(ServerProtocol& _protocol, std::shared_ptr<OutgoingQueue> _outgoingQueue,
                   const GameCommandFactory& _gameFactory, const LobbyCommandFactory& _lobbyFactory,
                   Lobby& _lobby, uint16_t _clientId, std::function<void()> _onFinished):
        outgoingQueue(std::move(_outgoingQueue)),
        gameFactory(_gameFactory),
        lobbyFactory(_lobbyFactory),
        lobby(_lobby),
        clientId(_clientId),
        protocol(_protocol),
        onFinished(std::move(_onFinished)) {}

void Receiver::run() {
    while (should_keep_running()) {
        try {
            const uint8_t operation = protocol.receiveByte();
            const auto lobbyOperation = static_cast<LobbyOperation>(operation);

            auto lobbyCommand = lobbyFactory.createCommand(clientId, lobbyOperation, protocol);
            if (lobbyCommand) {
                LobbyCommandResponse response = lobbyCommand->execute(lobby);
                const bool success = response.success;
                const auto gameId = response.gameId;

                outgoingQueue->push(std::make_unique<LobbyResponseMessage>(lobbyOperation,
                                                                           std::move(response)));

                if (success && gameId.has_value()) {
                    const std::shared_ptr<GameLoop> loop = lobby.getGameLoop(*gameId);
                    if (loop) {
                        loop->addSender(clientId, outgoingQueue);
                        activeGameLoop = loop;
                    }
                }
                if (success && lobbyOperation == LobbyOperation::QUIT_GAME) {
                    activeGameLoop.reset();
                }
                continue;
            }

            auto gameCommand = gameFactory.createCommand(
                    clientId, static_cast<GameOperation>(operation), protocol);
            if (!gameCommand) {
                std::cerr << "Unknown operation from client " << clientId << ". Stopping receiver."
                          << std::endl;
                break;
            }

            const std::shared_ptr<GameLoop> gameLoop = activeGameLoop.lock();
            if (gameLoop) {
                if (!gameLoop->pushCommand(std::move(gameCommand))) {
                    std::cerr << "Command queue full, closing client " << clientId << "."
                              << std::endl;
                    break;
                }
            } else {
                std::cerr << "Could not push command for client " << clientId
                          << " (not in a game?)." << std::endl;
            }
        } catch (const ClosedQueue&) {
            break;  
        } catch (const ConnectionClosedError&) {
            break; 
        } catch (const std::exception& e) {
            std::cerr << "Error receiving command: " << e.what() << std::endl;
            break;
        }
    }
    try {
        lobby.disconnectPlayer(clientId);
    } catch (const std::exception& e) {
        std::cerr << "Error disconnecting client " << clientId << ": " << e.what() << std::endl;
    }

    if (onFinished) {
        onFinished();
    }
}