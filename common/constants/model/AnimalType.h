#ifndef ANIMAL_TYPE_H
#define ANIMAL_TYPE_H
#include <cstdint>

enum class AnimalType : uint8_t {
    COW,     // Precio: 80 oro | Producto: Leche (30 oro) cada 2 días | Máx 5 por granja
    CHICKEN  // Precio: 20 oro | Producto: Huevo (3 oro) cada día | Máx 10 por granja
};
#endif
