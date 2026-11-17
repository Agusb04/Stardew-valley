#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>

// Lee el ancho y el alto de un PNG sin librerías de imágenes: están en los bytes 16 a 23 del
// archivo (cabecera IHDR), como números de 4 bytes. Devuelve false si no se pudo leer.
inline bool readPngSize(const std::filesystem::path& path, uint32_t& width, uint32_t& height) {
    std::ifstream file(path, std::ios::binary);
    unsigned char header[24];
    if (!file.read(reinterpret_cast<char*>(header), sizeof(header))) {
        return false;
    }
    auto number = [&header](int at) {
        return (static_cast<uint32_t>(header[at]) << 24) |
               (static_cast<uint32_t>(header[at + 1]) << 16) |
               (static_cast<uint32_t>(header[at + 2]) << 8) | static_cast<uint32_t>(header[at + 3]);
    };
    width = number(16);
    height = number(20);
    return true;
}
