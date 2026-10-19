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

    uint8_t days_since_last_production{0};
    bool has_product_ready{false};

public:
    FarmAnimal(uint16_t id, AnimalType type);

    // Transición de día
    void advance_day();

    // Recolección de productos
    bool collect_product();

    // Getters y Consultas
    uint16_t get_id() const { return id; }
    AnimalType get_type() const { return type; }
    bool is_product_ready() const { return has_product_ready; }

    // Métodos estáticos auxiliares (Límites y Precios del Enunciado)
    static uint8_t get_max_limit(AnimalType type);
    static uint32_t get_buy_price(AnimalType type);
    static uint32_t get_product_sell_price(AnimalType type);
};