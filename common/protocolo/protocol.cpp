#include "common/protocolo/protocol.h"

#include <arpa/inet.h>
#include <sys/socket.h>

#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

Protocol::Protocol(Socket&& socket): skt(std::move(socket)) {}

void Protocol::sendByte(uint8_t value) {
    int ret = skt.sendall(&value, sizeof(value));
    if (ret == 0) {
        throw ConnectionClosedError("Conexión cerrada al enviar uint8_t");
    }
}

void Protocol::sendU16(uint16_t value) {
    uint16_t endianValue = htons(value);
    int ret = skt.sendall(&endianValue, sizeof(endianValue));
    if (ret == 0) {
        throw ConnectionClosedError("Conexión cerrada al enviar uint16_t");
    }
}

void Protocol::sendU32(uint32_t value) {
    uint32_t endianValue = htonl(value);
    int ret = skt.sendall(&endianValue, sizeof(endianValue));
    if (ret == 0) {
        throw ConnectionClosedError("Conexión cerrada al enviar uint32_t");
    }
}

uint8_t Protocol::receiveByte() {
    uint8_t value;
    int ret = skt.recvall(&value, sizeof(value));
    if (ret == 0) {
        throw ConnectionClosedError("Conexión cerrada por el peer");
    }
    return value;
}

uint16_t Protocol::receiveU16() {
    uint16_t value;
    int ret = skt.recvall(&value, sizeof(value));
    if (ret == 0) {
        throw ConnectionClosedError("Conexión cerrada por el peer");
    }
    return ntohs(value);
}

uint32_t Protocol::receiveU32() {
    uint32_t value;
    int ret = skt.recvall(&value, sizeof(value));
    if (ret == 0) {
        throw ConnectionClosedError("Conexión cerrada por el peer");
    }
    return ntohl(value);
}

void Protocol::sendString(const std::string& str) {
    // El largo viaja en 16 bits: un string más largo se truncaría en silencio y desincronizaría
    // el stream. Se rechaza antes de enviar nada de este string.
    if (str.size() > std::numeric_limits<uint16_t>::max()) {
        throw std::length_error("String demasiado largo para el protocolo (máximo 65535 bytes)");
    }
    uint16_t length = static_cast<uint16_t>(str.size());
    sendU16(length);
    if (length == 0) {
        return;
    }
    int ret = skt.sendall(str.data(), length);
    if (ret == 0) {
        throw ConnectionClosedError("Conexión cerrada al enviar string");
    }
}

std::string Protocol::receiveString(uint16_t size) {
    std::string str(size, '\0');
    if (size == 0) {
        return str;
    }
    int ret = skt.recvall(str.data(), size);
    if (ret == 0) {
        throw ConnectionClosedError("Conexión cerrada por el peer");
    }
    return str;
}

void Protocol::shutdown() { skt.shutdown(SHUT_RDWR); }

void Protocol::close() { skt.close(); }
