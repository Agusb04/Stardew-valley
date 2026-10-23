#ifndef PROTOCOLO_H
#define PROTOCOLO_H

#include <cstdint>
#include <string>

#include "../networking/socket.h"

class Protocol {
protected:
    Socket skt;

public:
    explicit Protocol(Socket&& skt);

    // Primitivas de envío
    void send_byte(uint8_t byte);
    void send_u16(uint16_t numero);
    void send_string(const std::string& cadena);

    // Primitivas de recepción
    uint8_t receive_byte();
    uint16_t receive_u16();
    std::string receive_string(uint16_t largo);

    void shutdown();
    // Primitiva de cierre
    void close();

    ~Protocol() = default;
};

#endif  // PROTOCOLO_H