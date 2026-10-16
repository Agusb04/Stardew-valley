#ifndef PROTOCOLO_H
#define PROTOCOLO_H

#include <cstdint>
#include <string>

#include "networking/socket.h"

class Protocolo {
private:
    Socket skt;

public:
    explicit Protocolo(Socket&& skt);

    // Primitivas de envío
    void enviar_byte(uint8_t byte);
    void enviar_u16(uint16_t numero);
    void enviar_string(const std::string& cadena);

    // Primitivas de recepción
    uint8_t recibir_byte();
    uint16_t recibir_u16();
    std::string recibir_string(uint16_t largo);

    // Primitiva de cierre
    void cerrar();

    ~Protocolo() = default;
};

#endif  // PROTOCOLO_H