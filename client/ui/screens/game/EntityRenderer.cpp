#include "EntityRenderer.h"

#include <QImage>
#include <QString>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "SpriteAnchor.h"
#include "TextureCache.h"
#include "common/constants/model/AnimalType.h"
#include "common/constants/model/CropSpecies.h"
#include "common/constants/model/CropState.h"
#include "common/constants/model/DungeonHazard.h"
#include "common/constants/model/EnemyType.h"
#include "common/constants/model/EntityType.h"
#include "common/constants/model/ItemId.h"
#include "common/constants/model/MineralType.h"
#include "common/constants/model/QualityLevel.h"
#include "common/snapshots/PositionScale.h"

namespace {

constexpr const char* CROPS_SHEET = "assets/Farm/Crops/Spring Crops.png";
constexpr const char* ORE_SHEET = "assets/Caverns/Mining/ore.png";
constexpr const char* COW_IMAGE = "assets/Farm/Animals/Female Cow Brown.png";
constexpr const char* CHICKEN_IMAGE = "assets/Farm/Animals/Chicken Red.png";
constexpr const char* MILK_IMAGE = "assets/Farm/Animals/milk.png";
constexpr const char* EGG_IMAGE = "assets/Farm/Animals/egg.png";
constexpr const char* SKELETON_WALK =
        "assets/Caverns/Enemies/Skeleton/V1/enemies-skeleton1_movement.png";
constexpr const char* SKELETON_ATTACK =
        "assets/Caverns/Enemies/Skeleton/V1/enemies-skeleton1_attack.png";
constexpr const char* SKELETON_DEATH =
        "assets/Caverns/Enemies/Skeleton/V1/enemies-skeleton1_death.png";
constexpr const char* ORC_DEATH = "assets/Caverns/Enemies/Orcs/Orc_Death.png";
constexpr const char* VAMPIRE_DEATH = "assets/Caverns/Enemies/Vampire/enemies-vampire_death.png";
constexpr const char* ORC_WALK = "assets/Caverns/Enemies/Orcs/Orc_Walk.png";
constexpr const char* VAMPIRE_WALK = "assets/Caverns/Enemies/Vampire/enemies-vampire_movement.png";
constexpr const char* SKULL_FIRE = "assets/Caverns/Enemies/Skull/fire/fire_skull.png";
constexpr const char* SKULL_IDLE_PATTERN = "assets/Caverns/Enemies/Skull/Idle/v1/skull_v1_%1.png";
constexpr float ENEMY_FRAME_SECONDS = 0.12F;
constexpr int ENEMY_FRAME_SLOTS = 20;  // tapa el strip de muerte más largo (17 frames)
constexpr const char* CHEST_IMAGE = "assets/Caverns/items and trap_animation/chest/chest_1.png";

constexpr int CROP_FRAME_W = 16;
constexpr int CROP_FRAME_H = 32;
constexpr int ORE_FRAME_W = 29;
constexpr int ORE_FRAME_H = 31;

QImage crop(const QImage& source, int x, int y, int w, int h) {
    if (source.isNull()) {
        return QImage();
    }
    const int clampedX = std::clamp(x, 0, std::max(0, source.width() - 1));
    const int clampedY = std::clamp(y, 0, std::max(0, source.height() - 1));
    const int clampedW = std::min(w, source.width() - clampedX);
    const int clampedH = std::min(h, source.height() - clampedY);
    if (clampedW <= 0 || clampedH <= 0) {
        return QImage();
    }
    return source.copy(clampedX, clampedY, clampedW, clampedH);
}

QImage loadImage(const char* path) { return QImage(path); }

int oreRow(uint8_t subType) {
    switch (static_cast<MineralType>(subType)) {
        case MineralType::COAL:
            return 0;
        case MineralType::SILVER:
            return 1;
        case MineralType::LAPIS:
            return 2;
        case MineralType::GOLD:
            return 3;
    }
    return 0;
}

int cropColumn(uint8_t state) {
    switch (static_cast<CropState>(state)) {
        case CropState::SEEDED:
            return 0;
        case CropState::GROWING:
            return 2;
        case CropState::READY_TO_HARVEST:
            return 4;
        case CropState::WITHERED:
            return 5;
    }
    return 0;
}

const char* decorationImage(uint16_t itemId) {
    switch (static_cast<ItemId>(itemId)) {
        case ItemId::CHEST:
            return CHEST_IMAGE;
        case ItemId::CHAIR:
            return "assets/Misc/spr_deco_chair_01.png";
        case ItemId::CRATE:
            return "assets/Misc/spr_deco_crate_01.png";
        case ItemId::BARREL:
            return "assets/Misc/spr_deco_barrel_closed.png";
        case ItemId::WELL:
            return "assets/Misc/spr_deco_well.png";
        case ItemId::PAINTING:
            return "assets/Misc/spr_deco_picture_01.png";
        case ItemId::STATUE:
            return "assets/Misc/statue.png";
        case ItemId::SWORD_BARREL:
            return "assets/Misc/spr_deco_barrel_swords.png";
        case ItemId::WATER_BARREL:
            return "assets/Misc/spr_deco_barrel_water.png";
        case ItemId::FLOWERS:
            return "assets/Misc/spr_deco_flowers_house_01.png";
        case ItemId::BEAM:
            return "assets/Misc/spr_deco_beam.png";
        default:
            return CHEST_IMAGE;
    }
}

}  // namespace

bool EntityRenderer::load(SDL2pp::Renderer& renderer) {
    renderer_ = &renderer;
    return true;
}

SDL2pp::Texture* EntityRenderer::texture(uint64_t key, const QImage& image) {
    return cache_.get(key, [&]() { return textureFromImage(*renderer_, image); });
}

const std::vector<QImage>& EntityRenderer::enemyFrames(uint8_t subType, uint8_t state) {
    const uint32_t key = (static_cast<uint32_t>(state) << 8) | subType;
    const auto cached = enemyFrames_.find(key);
    if (cached != enemyFrames_.end()) {
        return cached->second;
    }

    std::vector<QImage> frames;
    switch (static_cast<EnemyType>(subType)) {
        case EnemyType::ORC: {
            const bool dead = state == 1;
            const QImage sheet = loadImage(dead ? ORC_DEATH : ORC_WALK);
            const int count = dead ? 4 : 8;
            for (int i = 0; i < count; ++i) {
                frames.push_back(crop(sheet, i * 100 + 32, 25, 32, 50));
            }
            break;
        }
        case EnemyType::SKELETON: {
            // state 1 = muerto, state 2 = golpeando, el resto = caminando.
            const QImage sheet = loadImage(state == 1 ? SKELETON_DEATH :
                                           state == 2 ? SKELETON_ATTACK :
                                                        SKELETON_WALK);
            const int count = state == 1 ? 17 : (state == 2 ? 9 : 10);
            for (int i = 0; i < count; ++i) {
                frames.push_back(crop(sheet, i * 32 + 8, 0, 16, 32));
            }
            break;
        }
        case EnemyType::VAMPIRE_MALE:
        case EnemyType::VAMPIRE_FEMALE: {
            const bool dead = state == 1;
            const QImage sheet = loadImage(dead ? VAMPIRE_DEATH : VAMPIRE_WALK);
            const int count = dead ? 14 : 8;
            for (int i = 0; i < count; ++i) {
                frames.push_back(crop(sheet, i * 32 + 4, 0, 16, 32));
            }
            break;
        }
        case EnemyType::SKULL_BLUE_FLAME:
        case EnemyType::SKULL_GREEN_FLAME:
            for (int i = 1; i <= 4; ++i) {
                frames.push_back(
                        loadImage(QString(SKULL_IDLE_PATTERN).arg(i).toUtf8().constData()));
            }
            break;
    }
    return enemyFrames_.emplace(key, std::move(frames)).first->second;
}

QImage EntityRenderer::entityImage(EntityType type, uint8_t subType, uint8_t state, int frame) {
    const QImage crops = loadImage(CROPS_SHEET);
    switch (type) {
        case EntityType::CROP: {
            const int row = std::clamp<int>(subType, 0, 3) * CROP_FRAME_H;
            return crop(crops, cropColumn(state) * CROP_FRAME_W, row, CROP_FRAME_W, CROP_FRAME_H);
        }
        case EntityType::ANIMAL:
            return loadImage(static_cast<AnimalType>(subType) == AnimalType::COW ? COW_IMAGE :
                                                                                   CHICKEN_IMAGE);
        case EntityType::ROCK: {
            // Columnas 2 y 3 del sheet tienen un contorno blanco que parecía un borde agregado;
            // solo se usan las dos primeras etapas del montón.
            const int stage = state >= 2 ? 1 : 0;
            const QImage ore = loadImage(ORE_SHEET);
            return crop(ore, stage * ORE_FRAME_W, oreRow(subType) * ORE_FRAME_H, ORE_FRAME_W,
                        ORE_FRAME_H);
        }
        case EntityType::ENEMY: {
            const std::vector<QImage>& frames = enemyFrames(subType, state);
            if (frames.empty()) {
                return QImage();
            }
            const int last = static_cast<int>(frames.size()) - 1;
            const std::size_t index =
                    state == 1 ? static_cast<std::size_t>(std::clamp(frame, 0, last)) :
                                 static_cast<std::size_t>(std::max(0, frame)) % frames.size();
            return frames[index];
        }
        case EntityType::CHEST:
            return loadImage(CHEST_IMAGE);
        case EntityType::DUNGEON_CHEST:
            return loadImage(
                    state == 0 ? CHEST_IMAGE :
                                 "assets/Caverns/items and trap_animation/chest/chest_open_4.png");
        case EntityType::DUNGEON_TRAP: {
            const auto trapState = static_cast<DungeonTrapState>(state);
            const auto trapType = static_cast<DungeonTrapType>(subType);
            if (trapType == DungeonTrapType::SPIKES) {
                const int stage = trapState == DungeonTrapState::ACTIVE ?
                                          1 :
                                          (trapState == DungeonTrapState::WARNING ? 4 : 3);
                return QImage(QString("assets/Caverns/items and trap_animation/peaks/peaks_%1.png")
                                      .arg(stage));
            }
            const int direction = trapType == DungeonTrapType::FLAME_DOWN ? 1 : 2;
            const int stage = trapState == DungeonTrapState::ACTIVE ?
                                      2 :
                                      (trapState == DungeonTrapState::WARNING ? 1 : 4);
            return QImage(QString("assets/Caverns/items and trap_animation/flamethrower/"
                                  "flamethrower_%1_%2.png")
                                  .arg(direction)
                                  .arg(stage));
        }
        case EntityType::DECORATION:
            return loadImage(decorationImage(subType));
        case EntityType::PROJECTILE:
            return loadImage(SKULL_FIRE);
    }
    return QImage();
}

QImage EntityRenderer::groundImage(const GroundItemDTO& item) const {
    const uint16_t id = item.item.itemId;
    const QImage crops = loadImage(CROPS_SHEET);
    const QImage ore = loadImage(ORE_SHEET);
    switch (static_cast<ItemId>(id)) {
        case ItemId::PICKAXE:
            return loadImage("assets/Misc/pickaxe.png");
        case ItemId::SHOVEL:
            return loadImage("assets/Misc/shovel.png");
        case ItemId::SWORD:
            return loadImage("assets/Misc/sword.png");
        case ItemId::WATERING_CAN:
            return loadImage("assets/Misc/basket.png");
        case ItemId::MILK:
            return loadImage(MILK_IMAGE);
        case ItemId::EGG:
            return loadImage(EGG_IMAGE);
        case ItemId::COAL:
        case ItemId::SILVER:
        case ItemId::LAPIS:
        case ItemId::GOLD: {
            const uint8_t row = id == static_cast<uint16_t>(ItemId::COAL)   ? 0 :
                                id == static_cast<uint16_t>(ItemId::SILVER) ? 1 :
                                id == static_cast<uint16_t>(ItemId::LAPIS)  ? 2 :
                                                                              3;
            return crop(ore, 3 * ORE_FRAME_W, row * ORE_FRAME_H, ORE_FRAME_W, ORE_FRAME_H);
        }
        case ItemId::STRAWBERRY:
        case ItemId::GREEN_ONION:
        case ItemId::POTATO:
        case ItemId::PUMPKIN: {
            const int row = (id - static_cast<uint16_t>(ItemId::STRAWBERRY)) * CROP_FRAME_H;
            return crop(crops, 7 * CROP_FRAME_W, row, CROP_FRAME_W, CROP_FRAME_H);
        }
        case ItemId::STRAWBERRY_SEED:
        case ItemId::GREEN_ONION_SEED:
        case ItemId::POTATO_SEED:
        case ItemId::PUMPKIN_SEED: {
            const int row = (id - static_cast<uint16_t>(ItemId::STRAWBERRY_SEED)) * CROP_FRAME_H;
            return crop(crops, 6 * CROP_FRAME_W, row, CROP_FRAME_W, CROP_FRAME_H);
        }
        default:
            return loadImage(decorationImage(id));
    }
}

void EntityRenderer::render(SDL2pp::Renderer& renderer, const Camera& camera,
                            const SDL2pp::Point& viewport, const std::vector<EntityDTO>& entities,
                            const std::vector<GroundItemDTO>& items) {
    const float now =
            std::chrono::duration<float>(std::chrono::steady_clock::now().time_since_epoch())
                    .count();
    for (const auto& e: entities) {
        const EntityType type = static_cast<EntityType>(e.entityType);
        if (type == EntityType::ROCK && e.state == 255) {
            continue;  // ya se minó: el servidor manda 255 hasta que se re-genera el nivel
        }
        int frame = 0;
        if (type == EntityType::ENEMY) {
            if (e.state == 1) {
                // Muerto: se reproduce una vez y se queda en el último frame (no hace un loop).
                const auto start = deathStart_.find(e.id);
                if (start == deathStart_.end()) {
                    deathStart_[e.id] = now;
                }
                // Se acota al frame final antes de entrar en la key de cache: si el índice
                // siguiera creciendo, el módulo volvería al frame 0 y la muerte haría un loop.
                frame = std::min(static_cast<int>((now - deathStart_[e.id]) / ENEMY_FRAME_SECONDS),
                                 ENEMY_FRAME_SLOTS - 1);
            } else {
                deathStart_.erase(e.id);
                frame = static_cast<int>(now / ENEMY_FRAME_SECONDS) + static_cast<int>(e.id);
            }
        }
        const int cacheFrame = frame % ENEMY_FRAME_SLOTS;
        const uint64_t key = (static_cast<uint64_t>(cacheFrame) << 40) |
                             (static_cast<uint64_t>(type) << 24) |
                             (static_cast<uint64_t>(e.subType) << 16) | e.state;
        SDL2pp::Texture* tex = texture(key, entityImage(type, e.subType, e.state, frame));
        if (tex == nullptr) {
            continue;
        }

        const int screenX = camera.toScreenX(PositionScale::toCells(e.x), viewport.x);
        const int screenY = camera.toScreenY(PositionScale::toCells(e.y), viewport.y);

        int drawW = camera.tilePx;
        int drawH = camera.tilePx * 2;
        if (type == EntityType::ROCK) {
            // El mineral ocupa una sola celda: dibujarlo más alto lo mete en la pared de arriba.
            drawW = camera.tilePx;
            drawH = camera.tilePx;
        } else if (type == EntityType::ANIMAL || type == EntityType::CHEST ||
                   type == EntityType::DECORATION) {
            drawW = camera.tilePx * 2;
            drawH = camera.tilePx * 2;
        } else if (type == EntityType::ENEMY) {
            drawW = camera.tilePx * 2;
            drawH = camera.tilePx * 3;
        } else if (type == EntityType::DUNGEON_CHEST || type == EntityType::DUNGEON_TRAP) {
            drawW = camera.tilePx;
            drawH = camera.tilePx;
        } else if (type == EntityType::PROJECTILE) {
            // Llama de calavera: antes era media celda y casi no se veía.
            drawW = camera.tilePx * 3 / 4;
            drawH = camera.tilePx * 3 / 4;
        }

        // El mineral se centra en su celda: con la ancla de los sprites altos quedaría media
        // celda abajo y el click daría una celda distinta de la que tiene la roca.
        const bool centered = type == EntityType::ROCK || type == EntityType::PROJECTILE ||
                              type == EntityType::DUNGEON_CHEST || type == EntityType::DUNGEON_TRAP;
        int dstX = screenX - drawW / 2;
        int dstY = centered ? screenY - drawH / 2 :
                              SpriteAnchor::feetY(screenY, camera.tilePx) - drawH;
        if (type == EntityType::DUNGEON_TRAP) {
            const auto trapType = static_cast<DungeonTrapType>(e.subType);
            if (trapType == DungeonTrapType::FLAME_DOWN) {
                dstY -= camera.tilePx;
                drawH *= 2;
            } else if (trapType == DungeonTrapType::FLAME_RIGHT) {
                dstX -= camera.tilePx;
                drawW *= 2;
            }
        }
        SDL2pp::Rect dst(dstX, dstY, drawW, drawH);
        renderer.Copy(*tex, SDL2pp::NullOpt, dst);
    }

    for (const auto& item: items) {
        const uint64_t key =
                0xA0000000ULL | (static_cast<uint64_t>(item.item.itemId) << 8) | item.item.quality;
        SDL2pp::Texture* tex = texture(key, groundImage(item));
        if (tex == nullptr) {
            continue;
        }
        const int screenX = camera.toScreenX(PositionScale::toCells(item.x), viewport.x);
        const int screenY = camera.toScreenY(PositionScale::toCells(item.y), viewport.y);
        const int size = camera.tilePx;
        const SDL2pp::Rect dst(screenX - size / 2,
                               SpriteAnchor::feetY(screenY, camera.tilePx) - size, size, size);
        renderer.Copy(*tex, SDL2pp::NullOpt, dst);

        // Distintivo de calidad: plateado, dorado, violeta o contorno blanco (el nivel base no
        // lleva marca). El mismo QualityLevel que usa el servidor para el precio.
        switch (static_cast<QualityLevel>(item.item.quality)) {
            case QualityLevel::GOOD:
                renderer.SetDrawColor(SDL2pp::Color(200, 200, 205, 255));
                break;
            case QualityLevel::EXCELLENT:
                renderer.SetDrawColor(SDL2pp::Color(235, 190, 60, 255));
                break;
            case QualityLevel::INCREDIBLE:
                renderer.SetDrawColor(SDL2pp::Color(165, 90, 220, 255));
                break;
            case QualityLevel::PERFECT:
                renderer.SetDrawColor(SDL2pp::Color(255, 255, 255, 255));
                renderer.DrawRect(dst);
                break;
            case QualityLevel::BASE:
            default:
                continue;
        }
        const int badge = std::max(5, size / 8);
        renderer.FillRect(SDL2pp::Rect(dst.x + dst.w - badge - 2, dst.y + 2, badge, badge));
    }
}

void EntityRenderer::shutdown() {
    cache_.clear();
    enemyFrames_.clear();
    deathStart_.clear();
}
