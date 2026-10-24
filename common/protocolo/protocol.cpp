#include "protocol.h"

#include <stdexcept>
#include <utility>

#include <arpa/inet.h>
#include <sys/socket.h>

Protocol::Protocol(Socket&& socket): skt(std::move(socket)) {}

void Protocol::sendByte(uint8_t value) {
    int ret = skt.sendall(&value, sizeof(value));
    if (ret == 0) {
        throw std::runtime_error("Conexión cerrada al enviar uint8_t");
    }
}

void Protocol::sendU16(uint16_t value) {
    uint16_t endianValue = htons(value);
    int ret = skt.sendall(&endianValue, sizeof(endianValue));
    if (ret == 0) {
        throw std::runtime_error("Conexión cerrada al enviar uint16_t");
    }
}

uint8_t Protocol::receiveByte() {
    uint8_t value;
    int ret = skt.recvall(&value, sizeof(value));
    if (ret == 0) {
        throw std::runtime_error("Conexión cerrada por el peer");
    }
    return value;
}

uint16_t Protocol::receiveU16() {
    uint16_t value;
    int ret = skt.recvall(&value, sizeof(value));
    if (ret == 0) {
        throw std::runtime_error("Conexión cerrada por el peer");
    }
    return ntohs(value);
}

void Protocol::sendString(const std::string& str) {
    uint16_t length = static_cast<uint16_t>(str.size());
    sendU16(length);
    if (length == 0) {
        return;
    }
    int ret = skt.sendall(str.data(), length);
    if (ret == 0) {
        throw std::runtime_error("Conexión cerrada al enviar string");
    }
}

std::string Protocol::receiveString(uint16_t size) {
    std::string str(size, '\0');
    if (size == 0) {
        return str;
    }
    int ret = skt.recvall(str.data(), size);
    if (ret == 0) {
        throw std::runtime_error("Conexión cerrada por el peer");
    }
    return str;
}

void Protocol::shutdown() { skt.shutdown(SHUT_RDWR); }

void Protocol::close() { skt.close(); }