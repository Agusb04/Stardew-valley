#pragma once

#include <cstdint>

#include "server/model/farming/crop_types.h"

enum class CropState : uint8_t { SEEDED, GROWING, READY_TO_HARVEST, WITHERED };

class Crop {
private:
    uint16_t id;
    CropSpecies species;
    CropState state{CropState::SEEDED};

    uint8_t required_water_per_day;
    uint8_t required_growth_days;
    uint32_t base_price;
    bool is_multi_harvest{false};

    // Estado dinámico diario
    uint8_t current_water_today{0};
    uint8_t current_growth_days{0};
    uint16_t hours_waiting_for_water{0};
    uint16_t hours_waiting_for_harvest{0};

    QualityLevel final_quality{QualityLevel::BASE};

    void configure_species_attributes();
    QualityLevel calculate_final_quality(float luck_factor);

public:
    Crop(uint16_t id, CropSpecies species);

    // Acciones del jugador
    bool water();  // Retorna true si sumó un riego válido
    bool harvest(uint32_t& out_sell_price, QualityLevel& out_quality, float luck_factor);

    // Avance del tiempo (Game Loop)
    void update_hourly_tick();  // Para acumular métricas de velocidad
    void advance_day();         // Ejecutado al cambio de jornada

    // Consultas
    uint16_t get_id() const { return id; }
    CropSpecies get_species() const { return species; }
    CropState get_state() const { return state; }
    bool needs_water() const;
    bool is_ready_for_harvest() const { return state == CropState::READY_TO_HARVEST; }
};