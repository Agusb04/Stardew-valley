#include "server/network/acceptor_thread.h"

#include <iostream>
#include <memory>
#include <string>
#include <utility>

AcceptorThread::AcceptorThread(const std::string& service,
                               ClientConnectionCreator create_client_connection):
        acceptor_socket(service.c_str()),
        create_client_connection(std::move(create_client_connection)) {}

AcceptorThread::~AcceptorThread() {
    AcceptorThread::stop();
    join();
}

void AcceptorThread::run() {
    try {
        while (should_keep_running()) {
            Socket peer = acceptor_socket.accept();
            try {
                auto connection = create_client_connection(std::move(peer));
                connection->start();
                connections.push_back(std::move(connection));
            } catch (const std::exception& e) {
                std::cerr << "Could not start client connection: " << e.what() << std::endl;
            }
            reap_dead_connections();
        }
    } catch (const std::exception& e) {
        if (should_keep_running()) {
            std::cerr << "Acceptor error: " << e.what() << std::endl;
        }
    }
    kill_all_connections();
}

void AcceptorThread::stop() {
    Thread::stop();
    try {
        acceptor_socket.shutdown(SHUT_RDWR);
    } catch (const std::exception&) {
    }
}

void AcceptorThread::reap_dead_connections() {
    connections.remove_if([](const std::unique_ptr<ClientConnection>& connection) {
        return !connection->is_alive();
    });
}

void AcceptorThread::kill_all_connections() {
    for (auto& c: connections) {
        c->stop();
    }
    connections.clear();
}