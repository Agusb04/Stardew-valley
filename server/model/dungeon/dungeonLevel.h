#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <random>
#include <unordered_set>
#include <utility>
#include <vector>

#include "common/config/game_config.h"
#include "common/constants/model/DungeonHazard.h"
#include "server/model/entities/enemy.h"
#include "server/model/entities/enemy_factory.h"
#include "server/model/mining/rockNode.h"

class HordeIdGenerator {
private:
    uint16_t nextId{1};

public:
    uint16_t next() { return nextId++; }
};

// Proyectil temporal de una calavera: viaja en línea recta, dentro de su nivel.
struct SkullProjectile {
    uint16_t id{};
    EnemyType type{};
    Position position;
    Position direction;
    float remainingDistance = 0.0F;
    float damage = 0.0F;
};

struct DungeonTreasure {
    uint16_t id{};
    Position position;
    uint32_t gold = 0;
};

struct DungeonTrap {
    uint16_t id{};
    Position position;  // Celda de piso afectada, no la pared emisora.
    DungeonTrapType type{};
    float phase{0.0F};
    std::unordered_set<uint16_t> hitPlayers;

    DungeonTrapState state() const;
    void advance(float deltaTime);
};

class DungeonLevel {
private:
    uint8_t levelNumber;
    std::vector<RockNode> rocks;
    std::vector<std::unique_ptr<Enemy>> enemies;
    std::vector<SkullProjectile> projectiles;
    std::vector<DungeonTreasure> treasures;
    std::vector<DungeonTrap> traps;
    std::vector<std::pair<Position, DungeonTrapType>> wallTrapCells;
    // Pinchos puestos en el editor. Si el nivel no tiene ninguno, se reparten 2 al azar.
    std::vector<Position> spikeCells;
    const GameConfig& config;
    EnemyFactory enemyFactory;
    std::mt19937 rng;
    uint16_t nextId{1};
    // Contador compartido entre niveles de la misma mazmorra.
    std::shared_ptr<HordeIdGenerator> hordeIds;
    // Celdas caminables del nivel (centros de celda, tomadas del mapa) donde pueden aparecer rocas
    // y enemigos; `freeCells` son las que quedan sin usar en el reparto actual.
    std::vector<Position> spawnCells;
    std::vector<Position> freeCells;

    std::optional<Position> takeFreeCell();
    std::vector<Position> takeFreeCellsNear(const Position& center, std::size_t count);
    static std::vector<Position> cellsNear(const std::vector<Position>& source,
                                           const Position& center, std::size_t count);

    MineralType getMineralType();
    void generateNodes();
    void generateHazards();
    void enemySpawn();
    void ensureEnemy();
    bool rollChance(float probability);
    int chance();

    void spawnSkulls();
    void spawnOrcs();
    void spawnVampires();
    void spawnSkeletons();
    void updateVampireFrenzy();

public:
    DungeonLevel(uint8_t levelNumber, const GameConfig& config,
                 std::shared_ptr<HordeIdGenerator> hordeIds, std::vector<Position> spawnCells,
                 std::vector<std::pair<Position, DungeonTrapType>> wallTrapCells = {},
                 std::vector<Position> spikeCells = {});

    DungeonLevel(const DungeonLevel&) = delete;
    DungeonLevel& operator=(const DungeonLevel&) = delete;
    DungeonLevel(DungeonLevel&&) = default;
    DungeonLevel& operator=(DungeonLevel&&) = delete;

    void populateSpawns();
    void updateTick(float deltaTime);
    void spawnOrcHorde(const Position& center);
    // Avisa de sangre derramada en una posición: los vampiros muertos cerca reviven.
    void notifyBloodAt(const Position& position, float radius);

    uint8_t getLevelNumber() const { return levelNumber; }
    const std::vector<RockNode>& getRocks() const { return rocks; }
    const std::vector<std::unique_ptr<Enemy>>& getEnemies() const { return enemies; }

    const std::vector<DungeonTreasure>& getTreasures() const { return treasures; }
    const std::vector<DungeonTrap>& getTraps() const { return traps; }
    uint32_t claimTreasure(uint16_t id);
    void forEachTrap(const std::function<void(DungeonTrap&)>& visit);
    void clearTraps() { traps.clear(); }

    const std::vector<SkullProjectile>& getProjectiles() const { return projectiles; }
    bool launchSkullProjectile(const Enemy& enemy, const Position& target, float range);
    // El callback devuelve true si el proyectil debe desaparecer.
    void updateProjectiles(const std::function<bool(SkullProjectile&)>& advance);

    // Escritura controlada: mantiene el invariante de que los enemigos se crean por el factory.
    Enemy* addEnemy(std::unique_ptr<Enemy> enemy) {
        Enemy* inserted = enemy.get();
        enemies.push_back(std::move(enemy));
        // cppcheck-suppress returnDanglingLifetime ; falso positivo: el Enemy ahora es de `enemies`
        return inserted;
    }
    RockNode* findUnminedRockAt(const Position& tilePosition);
    void addRock(uint16_t id, MineralType mineral, Position position,
                 const MaterialConfig& material) {
        rocks.emplace_back(id, mineral, position, material);
    }
    void clearRocks() { rocks.clear(); }
    void clearEnemies() {
        enemies.clear();
        projectiles.clear();
    }
};
