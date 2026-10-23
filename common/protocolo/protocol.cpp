#include "protocol.h"

#include <arpa/inet.h>
#include <sys/socket.h>

#include <stdexcept>
#include <utility>

Protocol::Protocol(Socket&& socket): skt(std::move(socket)) {}

void Protocol::send_byte(uint8_t valor) {
    int ret = skt.sendall(&valor, sizeof(valor));
    if (ret == 0) {
        throw std::runtime_error("Conexión cerrada al enviar uint8_t");
    }
}

void Protocol::send_u16(uint16_t valor) {
    uint16_t valorEndian = htons(valor);
    int ret = skt.sendall(&valorEndian, sizeof(valorEndian));
    if (ret == 0) {
        throw std::runtime_error("Conexión cerrada al enviar uint16_t");
    }
}

uint8_t Protocol::receive_byte() {
    uint8_t valor;
    int ret = skt.recvall(&valor, sizeof(valor));
    if (ret == 0) {
        throw std::runtime_error("Conexión cerrada por el peer");
    }
    return valor;
}

uint16_t Protocol::receive_u16() {
    uint16_t valor;
    int ret = skt.recvall(&valor, sizeof(valor));
    if (ret == 0) {
        throw std::runtime_error("Conexión cerrada por el peer");
    }
    return ntohs(valor);
}

void Protocol::send_string(const std::string& str) {
    uint16_t length = static_cast<uint16_t>(str.size());
    send_u16(length);
    if (length == 0) {
        return;  
    }
    int ret = skt.sendall(str.data(), length);
    if (ret == 0) {
        throw std::runtime_error("Conexión cerrada al enviar string");
    }
}

std::string Protocol::receive_string(uint16_t largo) {
    std::string str(largo, '\0');
    if (largo == 0) {
        return str;
    }
    int ret = skt.recvall(str.data(), largo);
    if (ret == 0) {
        throw std::runtime_error("Conexión cerrada por el peer");
    }
    return str;
}

void Protocol::shutdown() { skt.shutdown(SHUT_RDWR); }

void Protocol::close() { skt.close(); }