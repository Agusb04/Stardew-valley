#pragma once

#include <cstdint>

#include "server/model/farming/cropTypes.h"

enum class CropState : uint8_t { SEEDED, GROWING, READY_TO_HARVEST, WITHERED };

class Crop {
private:
    uint16_t id;
    CropSpecies species;
    CropState state{CropState::SEEDED};

    uint8_t requiredWaterPerDay;
    uint8_t requiredGrowthDays;
    uint32_t basePrice;
    bool isMultiHarvest{false};

    // Estado dinámico diario
    uint8_t currentWaterToday{0};
    uint8_t currentGrowthDays{0};
    uint16_t hoursWaitingForWater{0};
    uint16_t hoursWaitingForHarvest{0};

    QualityLevel finalQuality{QualityLevel::BASE};

    void configureSpeciesAttributes();
    QualityLevel calculateFinalQuality(float luckFactor);

public:
    Crop(uint16_t id, CropSpecies species);

    // Acciones del jugador
    bool water();  // Retorna true si sumó un riego válido
    bool harvest(uint32_t& outSellPrice, QualityLevel& outQuality, float luckFactor);

    // Avance del tiempo (Game Loop)
    void updateHourlyTick();  // Para acumular métricas de velocidad
    void advanceDay();        // Ejecutado al cambio de jornada

    // Consultas
    uint16_t getId() const { return id; }
    CropSpecies getSpecies() const { return species; }
    CropState getState() const { return state; }
    bool needsWater() const;
    bool isReadyForHarvest() const { return state == CropState::READY_TO_HARVEST; }
};