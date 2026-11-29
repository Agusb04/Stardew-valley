#ifndef TESTS_SUPPORT_WIRE_PAIR_H
#define TESTS_SUPPORT_WIRE_PAIR_H
#pragma once

#include <unistd.h>

#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

#include "client/network/ClientProtocol.h"
#include "common/networking/socket.h"
#include "server/protocol/ServerProtocol.h"

namespace test_support {

// Par de protocolos conectados entre sí. El puerto se elige por proceso para poder correr los
// tests con ctest -j sin colisiones entre archivos.
struct WirePair {
    ServerProtocol server;
    ClientProtocol client;

    static WirePair make() {
        static std::uint16_t next = static_cast<std::uint16_t>(34600 + ::getpid() % 500);
        const std::string port = std::to_string(next++);
        Socket listener(port.c_str());
        Socket clientSocket("127.0.0.1", port.c_str());
        Socket serverSocket = listener.accept();
        return WirePair{ServerProtocol(std::move(serverSocket)),
                        ClientProtocol(std::move(clientSocket))};
    }
};

template <typename T>
T receiveAs(ClientProtocol& client) {
    const ServerMessage message = client.receiveMessage();
    const T* value = std::get_if<T>(&message);
    if (value == nullptr) {
        throw std::runtime_error("Tipo de mensaje inesperado");
    }
    return *value;
}

}  // namespace test_support

#endif  // TESTS_SUPPORT_WIRE_PAIR_H
