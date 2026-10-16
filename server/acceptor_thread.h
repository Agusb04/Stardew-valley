#ifndef SERVER_ACCEPTOR_THREAD_H
#define SERVER_ACCEPTOR_THREAD_H

#include <functional>
#include <string>

#include "common/networking/socket.h"
#include "common/thread.h"

class AcceptorThread final : public Thread {
public:
    using ClientConnectionCreator = std::function<void(Socket&&)>;

    AcceptorThread(const std::string& service, ClientConnectionCreator create_client_connection);

    void run() override;
    void stop() override;

private:
    Socket acceptor_socket;
    ClientConnectionCreator create_client_connection;
};

#endif  // SERVER_ACCEPTOR_THREAD_H
