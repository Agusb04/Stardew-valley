#ifndef COMMON_CONFIG_GAME_CONFIG_H
#define COMMON_CONFIG_GAME_CONFIG_H

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "common/constants/model/AnimalType.h"
#include "common/constants/model/CropSpecies.h"
#include "common/constants/model/EnemyType.h"
#include "common/constants/model/ItemId.h"
#include "common/constants/model/MineralType.h"
#include "common/constants/model/QualityLevel.h"

// El día de juego va de las 6:00 a las 2:00: 20 horas de juego.
inline constexpr float GAME_HOURS_PER_DAY = 20.0F;

enum class DaySpeed : std::uint8_t {
    SLOW,
    MEDIUM,
    FAST,
};

struct EnemyStatsConfig {
    float health{0.0F};
    float damage{0.0F};
    float speed{0.0F};
    std::uint32_t gold_min{0};
    std::uint32_t gold_max{0};
    float spawn_probability{0.0F};
    std::uint8_t minimum_dungeon_level{0};
};

struct DayDurationConfig {
    float slow_seconds{1200.0F};
    float medium_seconds{840.0F};
    float fast_seconds{480.0F};

    [[nodiscard]] float seconds_for(DaySpeed speed) const {
        switch (speed) {
            case DaySpeed::SLOW:
                return slow_seconds;
            case DaySpeed::MEDIUM:
                return medium_seconds;
            case DaySpeed::FAST:
                return fast_seconds;
        }

        return medium_seconds;
    }
};

struct GameRulesConfig {
    DaySpeed day_speed{DaySpeed::MEDIUM};
    DayDurationConfig day_duration;
    std::uint16_t max_players{4};

    [[nodiscard]] float day_duration_seconds() const { return day_duration.seconds_for(day_speed); }
};

struct PlayerConfig {
    float initial_health{100.0F};
    float initial_energy{100.0F};
    float weapon_damage{10.0F};
    // En celdas por segundo (una unidad de posición es una celda del mapa).
    float movement_speed{5.0F};
    // Vida que se recupera por segundo con el tiempo (0 = sin recuperación pasiva).
    float health_regen_per_second{0.0F};
    // Segundos sin recibir daño antes de que empiece a recuperarse la vida.
    float health_regen_delay_seconds{5.0F};
    // Energía que consume cada acción exitosa (herramientas y ataque).
    float action_energy_cost{1.5F};
    // Energía que cuesta empezar a hablar con un comerciante.
    float merchant_energy_cost{0.5F};
    std::uint32_t initial_gold_min{0};
    std::uint32_t initial_gold_max{100};
    // Multiplicador de velocidad al correr (Shift).
    float run_speed_multiplier{1.5F};
};

// Persistencia de partidas en disco (server).
struct PersistenceConfig {
    // Carpeta donde el servidor guarda una partida por archivo (`<CODIGO>.toml`).
    std::string save_dir{"saves"};
};

// Mundos jugables (server). Cada mundo es un archivo `<mapId>.toml` hecho con el editor.
struct MapsConfig {
    std::string dir{"maps"};
    // Mundo que se usa cuando el cliente no pide ninguno (mapId vacío o "default").
    std::string default_map{"mundo_ejemplo"};
};

struct AudioConfig {
    std::uint8_t sound_volume{100};
    std::uint8_t music_volume{100};
};


struct MaterialConfig {
    std::uint16_t spawn_weight{1};
    std::uint8_t required_hits{1};
    float break_probability{0.0F};
    float orc_horde_probability{0.0F};
    std::uint8_t minimum_dungeon_level{1};
};

struct PriceConfig {
    std::optional<std::uint32_t> buy_price;
    std::optional<std::uint32_t> sell_price;
};

struct AnimalConfig {
    std::uint8_t max_per_farm{1};
    std::uint8_t production_interval_days{1};
    std::uint8_t product_quantity{1};
    // true: el producto cae al suelo al producirse (gallina).
    // false: queda en el animal hasta recolectarlo (vaca).
    bool drops_on_ground{false};
};

struct CropConfig {
    std::uint8_t required_water_per_day{1};
    std::uint8_t min_water_per_day{1};
    std::uint8_t growth_days{1};
    // Días hasta la siguiente cosecha sin volver a plantar. Sin valor = una sola cosecha.
    std::optional<std::uint8_t> regrowth_days;
};

struct QualityConfig {
    float water_penalty_per_hour{1.5F};
    float harvest_penalty_per_hour{2.0F};
    float good_min_score{50.0F};
    float excellent_min_score{65.0F};
    float incredible_min_score{80.0F};
    float perfect_min_score{95.0F};
    float max_luck_bonus{10.0F};
};

// Un item que pide un bundle de donación: cuál, cuántos y con qué calidad mínima.
struct BundleItemConfig {
    ItemId item{ItemId::COAL};
    std::uint8_t quantity{1};
    QualityLevel min_quality{QualityLevel::BASE};
};

// Requisitos del centro comunitario (server).
struct CommunityConfig {
    std::vector<BundleItemConfig> crops;
    std::vector<BundleItemConfig> metals;
    std::vector<BundleItemConfig> animal_products;
    std::uint32_t money_required{0};
    // Niveles consecutivos de mazmorra con un esqueleto eliminado.
    std::uint8_t skeleton_streak{1};
    // Orcos de una misma horda que hay que eliminar.
    std::uint8_t orc_horde_kills{1};
};

struct GameConfig {
    GameRulesConfig game;
    PlayerConfig player;
    AudioConfig audio;
    PersistenceConfig persistence;
    MapsConfig maps;

    std::unordered_map<EnemyType, EnemyStatsConfig> enemies;
    std::unordered_map<MineralType, MaterialConfig> materials;
    std::unordered_map<AnimalType, AnimalConfig> animals;
    std::unordered_map<std::string, PriceConfig> prices;
    std::unordered_map<CropSpecies, CropConfig> crops;
    QualityConfig quality;
    CommunityConfig community;
};


#endif  // COMMON_CONFIG_GAME_CONFIG_H
