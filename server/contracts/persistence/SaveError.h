#ifndef SAVE_ERROR_H
#define SAVE_ERROR_H

#include <stdexcept>
#include <string>

// Archivo de guardado ilegible: corrupto, con campos faltantes o inválidos, o de una versión
// desconocida.
class SaveError: public std::runtime_error {
public:
    explicit SaveError(const std::string& message): std::runtime_error(message) {}
};

#endif  // SAVE_ERROR_H
