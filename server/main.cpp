#include <cstdint>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <string>
#include <utility>

#include "common/commands/GameCommand.h"
#include "common/commands/GameCommandFactory.h"
#include "common/config/config_loader.h"
#include "common/queue.h"
#include "server/gameLoop.h"
#include "server/lobby/Lobby.h"
#include "server/network/ClientConnection.h"
#include "server/network/acceptor_thread.h"

namespace {
constexpr const char* CONFIG_PATH = "config/game.toml";
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <port>\n";
        return EXIT_FAILURE;
    }

    try {
        // La configuracion se carga una sola vez y vive durante toda la ejecucion
        // del servidor. Lobby y cada GameWorld conservan referencias a este objeto.
        const GameConfig config = ConfigLoader::load(CONFIG_PATH);

        Lobby lobby(config);
        // Los Receiver de todos los clientes publican sus comandos en esta cola.
        // El ruteo de esos comandos a la partida correspondiente se integra despues.
        Queue<std::unique_ptr<GameCommand>> commandQueue;
        GameCommandFactory commandFactory;
        GameLoop gameLoop(lobby);

        std::uint16_t nextClientId = 1;
        AcceptorThread acceptor(
                argv[1],
                [&commandQueue, &commandFactory, &nextClientId](Socket&& peer) {
                    return std::make_unique<ClientConnection>(std::move(peer), commandQueue,
                                                              commandFactory, nextClientId++);
                });

        gameLoop.start();
        acceptor.start();

        std::cout << "Server running on port " << argv[1] << ". Enter q to quit.\n";

        std::string input;
        while (std::getline(std::cin, input)) {
            if (input == "q") {
                break;
            }
        }

        gameLoop.stop();
        acceptor.stop();
        commandQueue.close();

        acceptor.join();
        gameLoop.join();

        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "Server error: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
