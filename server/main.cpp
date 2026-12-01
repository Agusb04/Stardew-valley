#include <cstdint>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <string>
#include <utility>

#include "common/config/config_loader.h"
#include "server/commands/GameCommandFactory.h"
#include "server/infrastructure/persistence/SaveStore.h"
#include "server/lobby/Lobby.h"
#include "server/lobby/commands/LobbyCommandFactory.h"
#include "server/network/ClientConnection.h"
#include "server/network/acceptor_thread.h"

static constexpr const char* CONFIG_PATH = "config/game.toml";

static void wait_for_quit() {
    char input = '\0';
    while (std::cin.get(input)) {
        if (input == 'q') {
            return;
        }
    }
}

int main(int argc, const char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <port>\n";
        return EXIT_FAILURE;
    }

    try {
        const GameConfig config = ConfigLoader::load(CONFIG_PATH);

        SaveStore saveStore(config.persistence.save_dir);
        Lobby lobby(config, true, LobbyLimits{}, &saveStore);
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

        wait_for_quit();
        std::cout << "Shutting down...\n";

        acceptor.stop();
        acceptor.join();
        lobby.saveAll();
        lobby.stopAll();

        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "Server error: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
