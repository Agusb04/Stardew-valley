#include <poll.h>
#include <pthread.h>
#include <unistd.h>

#include <atomic>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <utility>

#include "common/config/config_loader.h"
#include "server/commands/GameCommandFactory.h"
#include "server/infrastructure/persistence/SaveStore.h"
#include "server/lobby/Lobby.h"
#include "server/lobby/commands/LobbyCommandFactory.h"
#include "server/network/ClientConnection.h"
#include "server/network/acceptor_thread.h"

namespace {
constexpr const char* CONFIG_PATH = "config/game.toml";
constexpr int STDIN_POLL_MS = 200;

// Lee la entrada estándar buscando la línea `q` (o el fin de la entrada) y entonces se manda un
// SIGTERM al propio proceso. Usa poll + read en vez de std::getline: un hilo bloqueado en getline
// conserva el lock de `stdin` y `exit()` se colgaba al querer vaciar ese mismo FILE al terminar.
class StdinQuitWatcher {
private:
    std::atomic<bool> stopRequested{false};
    std::thread worker;

    void run() {
        std::string line;
        while (!stopRequested) {
            pollfd descriptor{STDIN_FILENO, POLLIN, 0};
            if (::poll(&descriptor, 1, STDIN_POLL_MS) <= 0) {
                continue;
            }
            char byte = 0;
            if (::read(STDIN_FILENO, &byte, 1) <= 0) {
                break;  // fin de la entrada
            }
            if (byte != '\n') {
                line.push_back(byte);
                continue;
            }
            if (line == "q") {
                break;
            }
            line.clear();
        }
        if (!stopRequested) {
            ::kill(::getpid(), SIGTERM);
        }
    }

public:
    StdinQuitWatcher(): worker([this]() { run(); }) {}
    StdinQuitWatcher(const StdinQuitWatcher&) = delete;
    StdinQuitWatcher& operator=(const StdinQuitWatcher&) = delete;
    ~StdinQuitWatcher() {
        stopRequested = true;
        worker.join();
    }
};
}  // namespace

int main(int argc, const char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <port>\n";
        return EXIT_FAILURE;
    }

    try {
        // La configuracion se carga una sola vez. Lobby y los GameLoop que crea
        // conservan referencias a este objeto, por lo que debe vivir durante
        // toda la ejecucion del servidor.
        // SIGINT y SIGTERM se bloquean antes de crear ningún hilo (todos heredan la máscara) y los
        // recibe un sigwait del hilo principal: Ctrl+C y kill apagan con guardado, no matan el
        // proceso.
        sigset_t shutdownSignals;
        sigemptyset(&shutdownSignals);
        sigaddset(&shutdownSignals, SIGINT);
        sigaddset(&shutdownSignals, SIGTERM);
        pthread_sigmask(SIG_BLOCK, &shutdownSignals, nullptr);

        const GameConfig config = ConfigLoader::load(CONFIG_PATH);

        // El store debe vivir más que el Lobby: las partidas lo usan hasta que se detienen.
        SaveStore saveStore(config.persistence.save_dir);
        Lobby lobby(config, /*autoStartGameLoops=*/true, LobbyLimits{}, &saveStore);
        const GameCommandFactory commandFactory;
        const LobbyCommandFactory lobbyCommandFactory;

        std::uint16_t nextClientId = 1;
        AcceptorThread acceptor(argv[1], [&lobby, &commandFactory, &lobbyCommandFactory,
                                          &nextClientId](Socket&& peer) {
            return std::make_unique<ClientConnection>(std::move(peer), commandFactory,
                                                      lobbyCommandFactory, lobby, nextClientId++);
        });

        acceptor.start();

        std::cout << "Server running on port " << argv[1]
                  << ". Enter q (or press Ctrl+C) to quit.\n";

        // Escribir `q` (o cerrar stdin) se convierte en un SIGTERM al propio proceso, así los tres
        // caminos de apagado (q, Ctrl+C, kill) terminan en el mismo sigwait.
        StdinQuitWatcher quitWatcher;

        int received = 0;
        sigwait(&shutdownSignals, &received);
        std::cout << "Shutting down...\n";

        acceptor.stop();
        acceptor.join();
        // Se guarda antes de detener los loops: así no se pierde el progreso del día en curso.
        lobby.saveAll();
        lobby.stopAll();

        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "Server error: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
