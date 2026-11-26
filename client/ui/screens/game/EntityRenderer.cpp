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
constexpr float NOT_OPENED = -1000.0F;
constexpr float CHEST_OPEN_FRAME_SECONDS = 0.12F;
constexpr int CHEST_OPEN_FRAMES = 4;
constexpr float COIN_SECONDS = 1.4F;  // cuánto dura la moneda saliendo del cofre
constexpr float COIN_FRAME_SECONDS = 0.1F;
constexpr float COIN_RISE_CELLS = 1.2F;
constexpr float COIN_FADE_SECONDS = 0.4F;
constexpr int COIN_FRAMES = 4;
constexpr const char* CHEST_OPEN_PATH = "assets/Caverns/items and trap_animation/chest/chest_open_";
constexpr const char* COIN_PATH = "assets/Caverns/items and trap_animation/coin/coin_";
constexpr float ANIMAL_FRAME_SECONDS = 0.18F;
constexpr float ANIMAL_STILL_SECONDS = 0.4F;  // sin moverse este tiempo = quieto
constexpr uint8_t ANIMAL_FACING_RIGHT = 2;
constexpr int ANIMAL_FRAMES = 4;
constexpr int ENEMY_FRAME_SLOTS = 20;  // tapa el strip de muerte más largo (17 frames)
constexpr const char* CHEST_IMAGE = "assets/Caverns/items and trap_animation/chest/chest_1.png";

constexpr int COW_FRAME_SIZE = 32;
constexpr int CHICKEN_FRAME_SIZE = 16;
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
        case ItemId::FENCE:
            return "assets/Misc/spr_deco_fence.png";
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
        case EntityType::SOIL:
            return loadImage(subType == 1 ? "assets/Misc/soil_watered.png" :
                                            "assets/Misc/soil_tilled.png");
        case EntityType::ANIMAL: {
            // Hoja de animación: la primera fila es el animal de costado, mirando a la izquierda.
            const bool cow = static_cast<AnimalType>(subType) == AnimalType::COW;
            const int size = cow ? COW_FRAME_SIZE : CHICKEN_FRAME_SIZE;
            const QImage sheet = loadImage(cow ? COW_IMAGE : CHICKEN_IMAGE);
            const QImage image = crop(sheet, (frame % ANIMAL_FRAMES) * size, 0, size, size);
            return (state & ANIMAL_FACING_RIGHT) != 0 ? image.mirrored(true, false) : image;
        }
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
            // Abierto: el cuadro `frame` (0 a 3) de la secuencia de apertura.
            return state == 0 ?
                           loadImage(CHEST_IMAGE) :
                           QImage(QString("%1%2.png")
                                          .arg(CHEST_OPEN_PATH)
                                          .arg(std::clamp(frame, 0, CHEST_OPEN_FRAMES - 1) + 1));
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
            // Las imágenes vienen para fuego hacia abajo (1) y hacia la derecha (2); las otras dos
            // direcciones son las mismas espejadas.
            const bool vertical = trapType == DungeonTrapType::FLAME_DOWN ||
                                  trapType == DungeonTrapType::FLAME_UP;
            const int stage = trapState == DungeonTrapState::ACTIVE ?
                                      2 :
                                      (trapState == DungeonTrapState::WARNING ? 1 : 4);
            const QImage image(QString("assets/Caverns/items and trap_animation/flamethrower/"
                                       "flamethrower_%1_%2.png")
                                       .arg(vertical ? 1 : 2)
                                       .arg(stage));
            if (trapType == DungeonTrapType::FLAME_UP) {
                return image.mirrored(false, true);
            }
            if (trapType == DungeonTrapType::FLAME_LEFT) {
                return image.mirrored(true, false);
            }
            return image;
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

void EntityRenderer::drawChestCoin(SDL2pp::Renderer& renderer, const Camera& camera,
                                   const SDL2pp::Rect& chest, float elapsed, float now) {
    const int coinFrame = static_cast<int>(now / COIN_FRAME_SECONDS) % COIN_FRAMES + 1;
    const uint64_t key = 0xC0000000ULL | static_cast<uint64_t>(coinFrame);
    SDL2pp::Texture* coin = texture(key, QImage(QString("%1%2.png").arg(COIN_PATH).arg(coinFrame)));
    if (coin == nullptr) {
        return;
    }
    // Sube desde la tapa del cofre y se desvanece al final.
    const int size = camera.tilePx * 3 / 4;
    const float progress = elapsed / COIN_SECONDS;
    const int rise =
            static_cast<int>(progress * COIN_RISE_CELLS * static_cast<float>(camera.tilePx));
    const SDL2pp::Rect dst(chest.x + (chest.w - size) / 2, chest.y - size / 2 - rise, size, size);
    const float remaining = COIN_SECONDS - elapsed;
    const float alpha = remaining >= COIN_FADE_SECONDS ? 1.0F : remaining / COIN_FADE_SECONDS;
    coin->SetBlendMode(SDL_BLENDMODE_BLEND);
    coin->SetAlphaMod(static_cast<uint8_t>(alpha * 255.0F));
    renderer.Copy(*coin, SDL2pp::NullOpt, dst);
    coin->SetAlphaMod(255);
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
        // El servidor mueve a los animales: se dibujan donde están, mirando hacia donde caminan y
        // quietos (primer cuadro) cuando no se mueven. El bit 1 del estado de dibujo es "mirando a
        // la derecha".
        uint8_t drawState = e.state;
        if (type == EntityType::ANIMAL) {
            AnimalMotion& motion = animalMotion_[e.id];
            if (e.x != motion.lastX || e.y != motion.lastY) {
                if (e.x != motion.lastX) {
                    motion.facingRight = e.x > motion.lastX;
                }
                motion.lastX = e.x;
                motion.lastY = e.y;
                motion.lastMoved = now;
            }
            if (motion.facingRight) {
                drawState = static_cast<uint8_t>(drawState | ANIMAL_FACING_RIGHT);
            }
            const bool walking = now - motion.lastMoved < ANIMAL_STILL_SECONDS;
            frame = walking ? static_cast<int>(now / ANIMAL_FRAME_SECONDS) : 0;
        }
        // El cofre se abre en una animación (solo si se lo vio cerrarse a abrirse: uno que ya
        // estaba abierto al llegar se muestra abierto del todo) y suelta una moneda que gira.
        float chestOpenElapsed = -1.0F;
        if (type == EntityType::DUNGEON_CHEST) {
            ChestOpening& opening = chestOpenings_[e.id];
            if (e.state == 0) {
                opening.seenClosed = true;
                opening.openedAt = NOT_OPENED;
            } else if (opening.seenClosed && opening.openedAt == NOT_OPENED) {
                opening.openedAt = now;
            }
            if (e.state != 0) {
                chestOpenElapsed = opening.openedAt == NOT_OPENED ? -1.0F : now - opening.openedAt;
                frame = chestOpenElapsed < 0.0F ?
                                CHEST_OPEN_FRAMES - 1 :
                                std::min(static_cast<int>(chestOpenElapsed /
                                                          CHEST_OPEN_FRAME_SECONDS),
                                         CHEST_OPEN_FRAMES - 1);
            }
        }
        const int cacheFrame = frame % ENEMY_FRAME_SLOTS;
        const uint64_t key = (static_cast<uint64_t>(cacheFrame) << 40) |
                             (static_cast<uint64_t>(type) << 24) |
                             (static_cast<uint64_t>(e.subType) << 16) | drawState;
        SDL2pp::Texture* tex = texture(key, entityImage(type, e.subType, drawState, frame));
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
        } else if (type == EntityType::ANIMAL) {
            // La vaca ocupa 2x2 celdas (frame de 32 px) y la gallina una sola (frame de 16 px).
            const bool cow = static_cast<AnimalType>(e.subType) == AnimalType::COW;
            drawW = camera.tilePx * (cow ? 2 : 1);
            drawH = drawW;
        } else if (type == EntityType::CHEST || type == EntityType::DECORATION) {
            drawW = camera.tilePx * 2;
            drawH = camera.tilePx * 2;
        } else if (type == EntityType::ENEMY) {
            drawW = camera.tilePx * 2;
            drawH = camera.tilePx * 3;
        } else if (type == EntityType::DUNGEON_CHEST || type == EntityType::DUNGEON_TRAP ||
                   type == EntityType::SOIL) {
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
            } else if (trapType == DungeonTrapType::FLAME_UP) {
                drawH *= 2;  // la pared está abajo: el fuego sube desde la celda de al lado
            } else if (trapType == DungeonTrapType::FLAME_LEFT) {
                drawW *= 2;  // la pared está a la derecha
            }
        }
        SDL2pp::Rect dst(dstX, dstY, drawW, drawH);
        renderer.Copy(*tex, SDL2pp::NullOpt, dst);

        if (chestOpenElapsed >= 0.0F && chestOpenElapsed < COIN_SECONDS) {
            drawChestCoin(renderer, camera, dst, chestOpenElapsed, now);
        }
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
