#ifndef ACCEPTOR_THREAD_H
#define ACCEPTOR_THREAD_H

#include <sys/socket.h>

#include <functional>
#include <list>
#include <memory>
#include <string>

#include "ClientConnection.h"
#include "common/networking/socket.h"
#include "common/thread.h"

class AcceptorThread final: public Thread {
public:
    using ClientConnectionCreator = std::function<std::unique_ptr<ClientConnection>(Socket&&)>;

    AcceptorThread(const std::string& service, ClientConnectionCreator create_client_connection);
    ~AcceptorThread() override;

    void run() override;
    void stop() override;

private:
    void reap_dead_connections();
    void kill_all_connections();

    Socket acceptor_socket;
    ClientConnectionCreator create_client_connection;
    std::list<std::unique_ptr<ClientConnection>> connections;
};

#endif
