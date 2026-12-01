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
#include "tests/support/PortAllocator.h"

namespace test_support {

struct WirePair {
    ServerProtocol server;
    ClientProtocol client;

    static WirePair make() {
        auto [port, listener] = test_support::makeListener();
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
