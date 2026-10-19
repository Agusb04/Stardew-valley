#pragma once

#include <cstdint>

enum class AnimalType : uint8_t {
    COW,     // Precio: 80 oro | Producto: Leche (30 oro) cada 2 días | Máx 5 por granja
    CHICKEN  // Precio: 20 oro | Producto: Huevo (3 oro) cada día | Máx 10 por granja
};

class FarmAnimal {
private:
    uint16_t id;
    AnimalType type;

    uint8_t daysSinceLastProduction{0};
    bool hasProductReady{false};

public:
    FarmAnimal(uint16_t id, AnimalType type);

    // Transición de día
    void advanceDay();

    // Recolección de productos
    bool collectProduct();

    // Getters y Consultas
    uint16_t getId() const { return id; }
    AnimalType getType() const { return type; }
    bool isProductReady() const { return hasProductReady; }

    // Métodos estáticos auxiliares (Límites y Precios del Enunciado)
    static uint8_t getMaxLimit(AnimalType type);
    static uint32_t getBuyPrice(AnimalType type);
    static uint32_t getProductSellPrice(AnimalType type);
};