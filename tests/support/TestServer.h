#ifndef TESTS_SUPPORT_TEST_SERVER_H
#define TESTS_SUPPORT_TEST_SERVER_H
#pragma once

#include <unistd.h>

#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <utility>

#include "client/network/NetworkClient.h"
#include "server/commands/GameCommandFactory.h"
#include "server/lobby/Lobby.h"
#include "server/lobby/commands/LobbyCommandFactory.h"
#include "server/network/ClientConnection.h"
#include "server/network/acceptor_thread.h"
#include "tests/test_config.h"

namespace test_support {

constexpr auto WAIT_TIMEOUT = std::chrono::seconds(5);

inline std::string nextServerPort() {
    static std::uint16_t next = static_cast<std::uint16_t>(34700 + ::getpid() % 300);
    return std::to_string(next++);
}

// Espera (con timeout) a que llegue un mensaje del tipo T que cumpla el predicado.
template <typename T>
std::optional<T> waitFor(NetworkClient& client, const std::function<bool(const T&)>& accept = {}) {
    const auto deadline = std::chrono::steady_clock::now() + WAIT_TIMEOUT;
    while (std::chrono::steady_clock::now() < deadline) {
        auto message = client.tryPopMessage();
        if (!message.has_value()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            continue;
        }
        if (const T* value = std::get_if<T>(&*message)) {
            if (!accept || accept(*value)) {
                return *value;
            }
        }
    }
    return std::nullopt;
}

// Servidor real en un hilo, con un puerto distinto por instancia para correr tests en paralelo.
class TestServer {
private:
    GameConfig config = makeTestConfig();
    Lobby lobby{config, /*autoStartGameLoops=*/true};
    GameCommandFactory commandFactory;
    LobbyCommandFactory lobbyCommandFactory;
    uint16_t nextClientId = 1;
    std::string port = nextServerPort();
    AcceptorThread acceptor{port, [this](Socket&& peer) {
                                return std::make_unique<ClientConnection>(
                                        std::move(peer), commandFactory, lobbyCommandFactory, lobby,
                                        nextClientId++);
                            }};

public:
    TestServer() { acceptor.start(); }
    ~TestServer() {
        acceptor.stop();
        acceptor.join();
        lobby.stopAll();
    }

    TestServer(const TestServer&) = delete;
    TestServer& operator=(const TestServer&) = delete;

    const std::string& listeningPort() const { return port; }
    uint16_t configuredMaxPlayers() const { return config.game.max_players; }
};

}  // namespace test_support

#endif  // TESTS_SUPPORT_TEST_SERVER_H
