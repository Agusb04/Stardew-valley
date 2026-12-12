#ifndef TESTS_SUPPORT_PORT_ALLOCATOR_H
#define TESTS_SUPPORT_PORT_ALLOCATOR_H
#pragma once

#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>

#include "common/networking/socket.h"

namespace test_support {


inline std::uint16_t allocatePort() {
    static constexpr const char* lockPath = "/tmp/taller_test_port_allocator.lock";
    const int fd = ::open(lockPath, O_CREAT | O_RDWR, 0644);
    if (fd < 0) {
        throw std::runtime_error("No se pudo abrir el lock de puertos de test");
    }
    if (::flock(fd, LOCK_EX) != 0) {
        ::close(fd);
        throw std::runtime_error("No se pudo tomar el lock de puertos de test");
    }

    char buffer[32] = {};
    const ssize_t readBytes = ::read(fd, buffer, sizeof(buffer) - 1);
    std::uint32_t next = 30000;
    if (readBytes > 0) {
        buffer[readBytes] = '\0';
        next = static_cast<std::uint32_t>(std::stoul(buffer));
    }

    const std::uint16_t port = static_cast<std::uint16_t>(30000 + (next % 20000));
    ++next;

    if (::ftruncate(fd, 0) == 0) {
        ::lseek(fd, 0, SEEK_SET);
        const std::string value = std::to_string(next);
        const ssize_t written = ::write(fd, value.c_str(), value.size());
        if (written != static_cast<ssize_t>(value.size())) {
            ::flock(fd, LOCK_UN);
            ::close(fd);
            throw std::runtime_error("No se pudo persistir el contador de puertos de test");
        }
    }

    ::flock(fd, LOCK_UN);
    ::close(fd);
    return port;
}

inline std::pair<std::string, Socket> makeListener() {
    for (int attempt = 0; attempt < 20; ++attempt) {
        const std::string port = std::to_string(allocatePort());
        try {
            return {port, Socket(port.c_str())};
        } catch (...) {
            continue;
        }
    }
    throw std::runtime_error("No se pudo bindear un listener de test");
}

}  // namespace test_support

#endif  // TESTS_SUPPORT_PORT_ALLOCATOR_H
