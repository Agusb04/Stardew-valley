#include "Receiver.h"

#include <iostream>
#include <memory>
#include <utility>

#include "common/GameOperation.h"
#include "common/constants/lobby/LobbyOperation.h"
#include "server/lobby/Lobby.h"
#include "server/lobby/commands/LobbyCommandFactory.h"
#include "server/network/SenderMessages/LobbyResponseMessage.h"

Receiver::Receiver(ServerProtocol& _protocol, Queue<std::unique_ptr<GameCommand>>& _commandQueue,
                   OutgoingQueue& _outgoingQueue, const GameCommandFactory& _gameFactory,
                   const LobbyCommandFactory& _lobbyFactory, Lobby& _lobby, uint16_t _clientId,
                   std::function<void()> _onFinished):
        commandQueue(_commandQueue),
        outgoingQueue(_outgoingQueue),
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
                outgoingQueue.push(std::make_unique<LobbyResponseMessage>(lobbyOperation,
                                                                          std::move(response)));
                continue;
            }

            auto gameCommand = gameFactory.createCommand(
                    clientId, static_cast<GameOperation>(operation), protocol);
            if (!gameCommand) {
                std::cerr << "Unknown operation from client " << clientId << ". Stopping receiver."
                          << std::endl;
                break;
            }
            commandQueue.push(std::move(gameCommand));
        } catch (const ClosedQueue& e) {
            std::cerr << "Command queue is closed. Stopping receiver." << std::endl;
            break;
        } catch (const std::exception& e) {
            std::cerr << "Error receiving command: " << e.what() << std::endl;
            break;
        }
    }

    if (onFinished) {
        onFinished();
    }
}
