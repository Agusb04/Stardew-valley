#include <cstdint>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <utility>

#include "common/commands/GameCommandFactory.h"
#include "common/config/config_loader.h"
#include "server/lobby/Lobby.h"
#include "server/lobby/commands/LobbyCommandFactory.h"
#include "server/network/ClientConnection.h"
#include "server/network/acceptor_thread.h"
#include "server/persistence/saveFormat.h"

namespace {
constexpr const char* CONFIG_PATH = "config/game.toml";
}

int main(int argc, const char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <port>\n";
        return EXIT_FAILURE;
    }

    try {
        // La configuracion se carga una sola vez. Lobby y los GameLoop que crea
        // conservan referencias a este objeto, por lo que debe vivir durante
        // toda la ejecucion del servidor.
        const GameConfig config = ConfigLoader::load(CONFIG_PATH);

        Lobby lobby(config, /*autoStartGameLoops=*/true,
                    std::filesystem::path(std::string(SaveFormat::ROOT_DIRECTORY)));
        const GameCommandFactory commandFactory;
        const LobbyCommandFactory lobbyCommandFactory;

        std::uint16_t nextClientId = 1;
        AcceptorThread acceptor(argv[1], [&lobby, &commandFactory, &lobbyCommandFactory,
                                          &nextClientId](Socket&& peer) {
            return std::make_unique<ClientConnection>(std::move(peer), commandFactory,
                                                      lobbyCommandFactory, lobby, nextClientId++);
        });

        acceptor.start();

        std::cout << "Server running on port " << argv[1] << ". Enter q to quit.\n";

        std::string input;
        while (std::getline(std::cin, input)) {
            if (input == "q") {
                break;
            }
        }

        acceptor.stop();
        acceptor.join();
        lobby.stopAll();

        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "Server error: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
