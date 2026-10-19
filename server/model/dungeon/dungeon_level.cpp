#include "server/model/dungeon/dungeon_level.h"

#include <random>

DungeonLevel::DungeonLevel(uint8_t level_number): level_number(level_number) { populate_spawns(); }

void DungeonLevel::populate_spawns() {
    rocks.clear();
    enemies.clear();

    static std::mt19937 rng(1357 + level_number);
    std::uniform_int_distribution<int> chance(1, 100);

    uint16_t next_id = 1;

    // 1. Generación de nodos minerales según probabilidades del enunciado
    // Simulamos 6 a 10 puntos de spawn de piedras por sala
    int rock_count = 6 + (level_number % 5);

    for (int i = 0; i < rock_count; ++i) {
        float x = static_cast<float>(i * 40 + 50);
        float y = static_cast<float>(level_number * 30 + 50);

        int roll = chance(rng);
        MineralType type;

        if (level_number >= 5 && roll <= 10) {
            type = MineralType::GOLD;
        } else if (roll <= 25) {
            type = MineralType::SILVER;
        } else if (roll <= 55) {
            type = MineralType::LAPIS;
        } else {
            type = MineralType::COAL;
        }

        rocks.emplace_back(next_id++, type, x, y);
    }

    // 2. Spawns de Enemigos
    if (chance(rng) <= 40) {
        EnemyType skull_type =
                (chance(rng) <= 50) ? EnemyType::SKULL_BLUE_FLAME : EnemyType::SKULL_GREEN_FLAME;
        enemies.emplace_back(next_id++, skull_type, 200.0f, 200.0f);
    }

    // Orcos: Spawnean en grupos de 3 a 6
    if (level_number >= 2 && chance(rng) <= 50) {
        int group_size = 3 + (chance(rng) % 4);  // 3 a 6 orcos
        for (int k = 0; k < group_size; ++k) {
            enemies.emplace_back(next_id++, EnemyType::ORC, 100.0f + (k * 20), 150.0f);
        }
    }

    // Vampiros: Spawnean en pareja (Vampiro y Vampira)
    if (level_number >= 6 && chance(rng) <= 30) {
        uint16_t male_id = next_id++;
        uint16_t female_id = next_id++;

        enemies.emplace_back(male_id, EnemyType::VAMPIRE_MALE, 300.0f, 100.0f, female_id);
        enemies.emplace_back(female_id, EnemyType::VAMPIRE_FEMALE, 320.0f, 100.0f, male_id);
    }

    // Esqueletos: Spawnean solos
    if (chance(rng) <= 60) {
        enemies.emplace_back(next_id++, EnemyType::SKELETON, 150.0f, 300.0f);
    }
}

void DungeonLevel::update_tick(float delta_time) {
    for (auto& enemy: enemies) {
        enemy.update_tick(delta_time);
    }
}
