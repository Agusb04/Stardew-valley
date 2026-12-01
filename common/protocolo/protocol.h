#ifndef PROTOCOLO_H
#define PROTOCOLO_H

#include <cstdint>
#include <stdexcept>
#include <string>

#include "../networking/socket.h"

// El peer cerró la conexión: es una condición esperada, no un error del protocolo.
class ConnectionClosedError: public std::runtime_error {
public:
    explicit ConnectionClosedError(const std::string& what): std::runtime_error(what) {}
};

class Protocol {
protected:
    Socket skt;

public:
    explicit Protocol(Socket&& skt);

    // Primitivas de envío
    void sendByte(uint8_t byte);
    void sendU16(uint16_t number);
    void sendString(const std::string& cadena);
    void sendU32(uint32_t number);
    // Primitivas de recepción
    uint8_t receiveByte();
    uint16_t receiveU16();
    std::string receiveString(uint16_t largo);
    uint32_t receiveU32();
    void shutdown();
    // Primitiva de cierre
    void close();

    ~Protocol() = default;
};

#endif  // PROTOCOLO_H
