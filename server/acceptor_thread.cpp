#include "server/acceptor_thread.h"

#include <exception>
#include <stdexcept>
#include <utility>

namespace {
constexpr int SHUTDOWN_BOTH_STREAMS = 2;
}

AcceptorThread::AcceptorThread(const std::string& service,
                               ClientConnectionCreator create_client_connection):
        acceptor_socket(service.c_str()),
        create_client_connection(std::move(create_client_connection)) {
    if (!this->create_client_connection) {
        throw std::invalid_argument("client connection creator must be valid");
    }
}

void AcceptorThread::run() {
    while (should_keep_running()) {
        try {
            Socket client_socket = acceptor_socket.accept();

            if (!should_keep_running()) {
                return;
            }

            /*
             * El socket aceptado se transfiere al codigo que construira
             * ClientConnection. Desde ese punto AcceptorThread deja de ser su
             * duenio. ClientConnection podra moverlo a su miembro Socket y
             * utilizarlo desde sus Receiver/Sender.
             */
            create_client_connection(std::move(client_socket));
        } catch (const std::exception&) {
            if (!should_keep_running()) {
                return;
            }
            throw;
        }
    }
}

void AcceptorThread::stop() {
    if (!should_keep_running()) {
        return;
    }

    Thread::stop();

    /*
     * accept() es bloqueante. Cambiar solamente la bandera de Thread no alcanza
     * para despertar al hilo, por eso se hace shutdown/close sobre el TDA Socket
     * del proyecto. No se usan directamente sockets de <sys/socket.h> aca.
     */
    try {
        acceptor_socket.shutdown(SHUTDOWN_BOTH_STREAMS);
    } catch (const std::exception&) {
        // Puede estar cerrandose o ya estar cerrado.
    }

    try {
        acceptor_socket.close();
    } catch (const std::exception&) {
        // El objetivo es desbloquear accept() y permitir que run() termine.
    }
}
