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
            auto connection = create_client_connection(std::move(peer));
            connection->start();
            connections.push_back(std::move(connection));
            reap_dead_connections();
        }
    } catch (const std::exception& e) {
        // Cierre normal: stop() cerró el socket aceptador.
        if (should_keep_running()) {
            std::cerr << "Acceptor error: " << e.what() << std::endl;
        }
    }
    kill_all_connections();
}

void AcceptorThread::stop() {
    Thread::stop();
    // shutdown() puede fallar (por ejemplo si el socket ya estaba cerrado); el close() se intenta
    // igual para no filtrar el descriptor.
    try {
        acceptor_socket.shutdown(SHUT_RDWR);
    } catch (const std::exception&) {
        // ya estaba cerrado
    }
    try {
        acceptor_socket.close();
    } catch (const std::exception&) {
        // ya estaba cerrado
    }
}

void AcceptorThread::reap_dead_connections() {
    // El destructor de ClientConnection hace stop() + join().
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
