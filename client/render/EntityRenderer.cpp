#include "EntityRenderer.h"

#include <SDL2/SDL_render.h>

#include <QColor>
#include <QImage>
#include <QPainter>
#include <QString>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "TextureCache.h"
#include "common/constants/model/AnimalType.h"
#include "common/constants/model/CropSpecies.h"
#include "common/constants/model/CropState.h"
#include "common/constants/model/DungeonHazard.h"
#include "common/constants/model/EnemyType.h"
#include "common/constants/model/EntityType.h"
#include "common/constants/model/ItemId.h"
#include "common/constants/model/QualityLevel.h"
#include "common/constants/ui/UIConstants.h"
#include "common/snapshots/PositionScale.h"
#include "render/sprites/CropSprite.h"
#include "render/sprites/DecorationSprite.h"
#include "render/sprites/ItemSpriteCatalog.h"
#include "render/sprites/OreSprite.h"
#include "render/sprites/SpriteAnchor.h"
namespace {
QImage tintedRed(const QImage& source) {
    QImage image = source.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    QPainter painter(&image);
    painter.setCompositionMode(QPainter::CompositionMode_SourceAtop);
    painter.fillRect(image.rect(), QColor(255, 0, 0, 110));
    return image;
}
QImage tintedGreen(const QImage& source) {
    QImage image = source.convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < image.height(); ++y) {
        auto* line = reinterpret_cast<QRgb*>(image.scanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const QRgb px = line[x];
            const int blue = qBlue(px);
            const int green = qGreen(px);
            line[x] = qRgba(qRed(px) / 2, std::max(blue, green), qRed(px) / 2, qAlpha(px));
        }
    }
    return image;
}
constexpr const char* COW_IMAGE = UIPaths::Items::COW;
constexpr const char* CHICKEN_IMAGE = UIPaths::Items::CHICKEN;
constexpr const char* SKELETON_WALK = UIPaths::Caverns::SKELETON_WALK;
constexpr const char* SKELETON_ATTACK = UIPaths::Caverns::SKELETON_ATTACK;
constexpr const char* SKELETON_DEATH = UIPaths::Caverns::SKELETON_DEATH;
constexpr const char* ORC_DEATH = UIPaths::Caverns::ORC_DEATH;
constexpr const char* VAMPIRE_DEATH = UIPaths::Caverns::VAMPIRE_DEATH;
constexpr const char* ORC_ATTACK = UIPaths::Caverns::ORC_ATTACK;
constexpr const char* VAMPIRE_ATTACK = UIPaths::Caverns::VAMPIRE_ATTACK;
constexpr const char* ORC_WALK = UIPaths::Caverns::ORC_WALK;
constexpr const char* VAMPIRE_WALK = UIPaths::Caverns::VAMPIRE_WALK;
constexpr const char* SKULL_FIRE = UIPaths::Caverns::SKULL_FIRE;
constexpr const char* SKULL_IDLE_PATTERN = UIPaths::Caverns::SKULL_IDLE_PATTERN;
constexpr float ENEMY_FRAME_SECONDS = 0.12F;
constexpr float NOT_OPENED = -1000.0F;
constexpr float CHEST_OPEN_FRAME_SECONDS = 0.12F;
constexpr int CHEST_OPEN_FRAMES = 4;
constexpr float COIN_SECONDS = 1.4F;
constexpr float COIN_FRAME_SECONDS = 0.1F;
constexpr float COIN_RISE_CELLS = 1.2F;
constexpr float COIN_FADE_SECONDS = 0.4F;
constexpr int COIN_FRAMES = 4;
constexpr const char* CHEST_OPEN_PATH = UIPaths::Caverns::CHEST_OPEN_PREFIX;
constexpr const char* COIN_PATH = UIPaths::Caverns::COIN_PREFIX;
constexpr float ANIMAL_FRAME_SECONDS = 0.18F;
constexpr float ANIMAL_STILL_SECONDS = 0.4F;
constexpr uint8_t ANIMAL_FACING_RIGHT = 2;
constexpr int ANIMAL_FRAMES = 4;
constexpr uint8_t ENEMY_FACING_LEFT_BIT = 0x20;
constexpr uint8_t ENEMY_FRENZY_BIT = 0x10;
constexpr int ENEMY_FRAME_SLOTS = 20;
constexpr const char* CHEST_IMAGE = UIPaths::Caverns::CHEST;
constexpr const char* FENCE_SHEET = "assets/Farm/Environment/Fence's copiar.png";
constexpr int COW_FRAME_SIZE = 32;
constexpr int CHICKEN_FRAME_SIZE = 16;
constexpr int NATIVE_CELL_PX = 16;
constexpr int CROP_FRAME_W = 16;
constexpr int CROP_FRAME_H = 32;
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
}  // namespace
bool EntityRenderer::load(SDL2pp::Renderer& renderer) {
    renderer_ = &renderer;
    return true;
}
SDL2pp::Texture* EntityRenderer::texture(uint64_t key, const std::function<QImage()>& makeImage) {
    return cache_.get(key, [&]() { return textureFromImage(*renderer_, makeImage()); });
}
const std::vector<QImage>& EntityRenderer::enemyFrames(uint8_t subType, uint8_t fullState) {
    const bool frenzy = (fullState & ENEMY_FRENZY_BIT) != 0;
    const uint8_t state = fullState & ~ENEMY_FRENZY_BIT;
    const uint32_t key = (static_cast<uint32_t>(fullState) << 8) | subType;
    const auto cached = enemyFrames_.find(key);
    if (cached != enemyFrames_.end()) {
        return cached->second;
    }
    std::vector<QImage> frames;
    switch (static_cast<EnemyType>(subType)) {
        case EnemyType::ORC: {
            const QImage sheet = loadImage(state == 1 ? ORC_DEATH :
                                           state == 2 ? ORC_ATTACK :
                                                        ORC_WALK);
            const int count = state == 1 ? 4 : (state == 2 ? 6 : 8);
            for (int i = 0; i < count; ++i) {
                frames.push_back(crop(sheet, i * 100 + 32, 25, 32, 50));
            }
            break;
        }
        case EnemyType::SKELETON: {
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
            const QImage sheet = loadImage(state == 1 ? VAMPIRE_DEATH :
                                           state == 2 ? VAMPIRE_ATTACK :
                                                        VAMPIRE_WALK);
            const int count = state == 1 ? 14 : (state == 2 ? 16 : 8);
            for (int i = 0; i < count; ++i) {
                frames.push_back(crop(sheet, i * 32 + 4, 0, 16, 32));
            }
            break;
        }
        case EnemyType::SKULL_BLUE_FLAME:
        case EnemyType::SKULL_GREEN_FLAME: {
            const bool green = static_cast<EnemyType>(subType) == EnemyType::SKULL_GREEN_FLAME;
            const char* pattern = SKULL_IDLE_PATTERN;
            for (int i = 1; i <= 4; ++i) {
                const QImage skull = loadImage(QString(pattern).arg(i).toUtf8().constData());
                frames.push_back(green ? tintedGreen(skull) : skull);
            }
            break;
        }
    }
    if (frenzy) {
        std::transform(frames.begin(), frames.end(), frames.begin(),
                       [](const QImage& frame) { return tintedRed(frame); });
    }
    return enemyFrames_.emplace(key, std::move(frames)).first->second;
}
QImage EntityRenderer::entityImage(EntityType type, uint16_t subType, uint8_t state, int frame) {
    const QImage crops = loadImage(CropSprite::SHEET);
    switch (type) {
        case EntityType::CROP: {
            const int row = std::clamp<int>(subType, 0, 3) * CROP_FRAME_H;
            return crop(crops, cropColumn(state) * CROP_FRAME_W, row, CROP_FRAME_W, CROP_FRAME_H);
        }
        case EntityType::SOIL:
            return loadImage(subType == 1 ? UIPaths::Items::SOIL_WATERED :
                                            UIPaths::Items::SOIL_TILLED);
        case EntityType::ANIMAL: {
            const bool cow = static_cast<AnimalType>(subType) == AnimalType::COW;
            const int size = cow ? COW_FRAME_SIZE : CHICKEN_FRAME_SIZE;
            const QImage sheet = loadImage(cow ? COW_IMAGE : CHICKEN_IMAGE);
            const QImage image = crop(sheet, (frame % ANIMAL_FRAMES) * size, 0, size, size);
            return (state & ANIMAL_FACING_RIGHT) != 0 ? image.mirrored(true, false) : image;
        }
        case EntityType::ROCK:
            return OreSprite::stageImage(OreSprite::row(subType), state);
        case EntityType::ENEMY: {
            const std::vector<QImage>& frames =
                    enemyFrames(static_cast<uint8_t>(subType),
                                static_cast<uint8_t>(state & ~ENEMY_FACING_LEFT_BIT));
            if (frames.empty()) {
                return QImage();
            }
            const int last = static_cast<int>(frames.size()) - 1;
            const bool dead = (state & 0x0F) == 1;
            const std::size_t index =
                    dead ? static_cast<std::size_t>(std::clamp(frame, 0, last)) :
                           static_cast<std::size_t>(std::max(0, frame)) % frames.size();
            return (state & ENEMY_FACING_LEFT_BIT) != 0 ? frames[index].mirrored(true, false) :
                                                          frames[index];
        }
        case EntityType::CHEST:
            return loadImage(CHEST_IMAGE);
        case EntityType::DUNGEON_CHEST:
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
                return QImage(QString(UIPaths::Caverns::PEAKS_PATTERN).arg(stage));
            }
            const bool vertical = trapType == DungeonTrapType::FLAME_DOWN ||
                                  trapType == DungeonTrapType::FLAME_UP;
            const int stage = trapState == DungeonTrapState::ACTIVE ?
                                      2 :
                                      (trapState == DungeonTrapState::WARNING ? 1 : 4);
            const QImage image(QString(UIPaths::Caverns::FLAMETHROWER_PATTERN)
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
            if (isFurniture(subType)) {
                return DecorationSprite::furnitureImage(subType, state == 1);
            }
            if (subType == static_cast<uint16_t>(ItemId::FENCE) && state == 1) {
                return loadImage(FENCE_SHEET).copy(0, 16, 16, 16);
            }
            return loadImage(DecorationSprite::imagePath(subType));
        case EntityType::PROJECTILE:
            return static_cast<EnemyType>(subType) == EnemyType::SKULL_GREEN_FLAME ?
                           tintedGreen(loadImage(SKULL_FIRE)) :
                           loadImage(SKULL_FIRE);
    }
    return QImage();
}
QImage EntityRenderer::groundImage(const GroundItemDTO& item) const {
    const QImage image = ItemSpriteCatalog::nativeImage(item.item.itemId);
    if (image.isNull()) {
        return loadImage(DecorationSprite::imagePath(item.item.itemId));
    }
    return image;
}
void EntityRenderer::drawChestCoin(SDL2pp::Renderer& renderer, const Camera& camera,
                                   const SDL2pp::Rect& chest, float elapsed, float now) {
    const int coinFrame = static_cast<int>(now / COIN_FRAME_SECONDS) % COIN_FRAMES + 1;
    const uint64_t key = 0xC0000000ULL | static_cast<uint64_t>(coinFrame);
    SDL2pp::Texture* coin = texture(
            key, [&]() { return QImage(QString("%1%2.png").arg(COIN_PATH).arg(coinFrame)); });
    if (coin == nullptr) {
        return;
    }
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
namespace {
SDL2pp::Point entitySize(const EntityDTO& e, EntityType type, int tilePx, SDL2pp::Texture& tex) {
    switch (type) {
        case EntityType::ROCK:
            return {tilePx, tilePx};
        case EntityType::ANIMAL: {
            const bool cow = static_cast<AnimalType>(e.subType) == AnimalType::COW;
            const int side = tilePx * (cow ? 2 : 1);
            return {side, side};
        }
        case EntityType::CHEST:
            return {tilePx, tilePx};
        case EntityType::DECORATION:
            return {std::max(4, tex.GetWidth() * tilePx / NATIVE_CELL_PX),
                    std::max(4, tex.GetHeight() * tilePx / NATIVE_CELL_PX)};
        case EntityType::ENEMY: {
            const auto enemyType = static_cast<EnemyType>(e.subType);
            if (enemyType == EnemyType::SKELETON) {
                return {tilePx * 5 / 4, tilePx * 5 / 2};
            }
            if (enemyType == EnemyType::SKULL_BLUE_FLAME ||
                enemyType == EnemyType::SKULL_GREEN_FLAME) {
                return {tilePx * 2, tilePx * 2};
            }
            return {tilePx * 2, tilePx * 3};
        }
        case EntityType::DUNGEON_CHEST:
        case EntityType::DUNGEON_TRAP:
        case EntityType::SOIL:
            return {tilePx, tilePx};
        case EntityType::PROJECTILE:
            return {tilePx * 3 / 4, tilePx * 3 / 4};
        default:
            return {tilePx, tilePx * 2};
    }
}
bool isCenteredOnCell(EntityType type) {
    return type == EntityType::ROCK || type == EntityType::PROJECTILE ||
           type == EntityType::DUNGEON_CHEST || type == EntityType::DUNGEON_TRAP ||
           type == EntityType::CHEST;
}
void extendForFlame(const EntityDTO& e, int tilePx, SDL2pp::Rect& dst) {
    switch (static_cast<DungeonTrapType>(e.subType)) {
        case DungeonTrapType::FLAME_DOWN:
            dst.y -= tilePx;
            dst.h *= 2;
            break;
        case DungeonTrapType::FLAME_RIGHT:
            dst.x -= tilePx;
            dst.w *= 2;
            break;
        case DungeonTrapType::FLAME_UP:
            dst.h *= 2;
            break;
        case DungeonTrapType::FLAME_LEFT:
            dst.w *= 2;
            break;
        default:
            break;
    }
}
void drawQualityBadge(SDL2pp::Renderer& renderer, QualityLevel quality, const SDL2pp::Rect& dst,
                      int size) {
    switch (quality) {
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
            return;
    }
    const int badge = std::max(5, size / 8);
    renderer.FillRect(SDL2pp::Rect(dst.x + dst.w - badge - 2, dst.y + 2, badge, badge));
}
}  // namespace
int EntityRenderer::enemyFrame(const EntityDTO& e, float now) {
    if ((e.state & ~ENEMY_FRENZY_BIT) != 1) {
        deathStart_.erase(e.id);
        return static_cast<int>(now / ENEMY_FRAME_SECONDS) + static_cast<int>(e.id);
    }
    const auto start = deathStart_.find(e.id);
    if (start == deathStart_.end()) {
        deathStart_[e.id] = now;
    }
    return std::min(static_cast<int>((now - deathStart_[e.id]) / ENEMY_FRAME_SECONDS),
                    ENEMY_FRAME_SLOTS - 1);
}
uint8_t EntityRenderer::enemyDrawState(const EntityDTO& e) {
    const auto enemyType = static_cast<EnemyType>(e.subType);
    const bool skull =
            enemyType == EnemyType::SKULL_BLUE_FLAME || enemyType == EnemyType::SKULL_GREEN_FLAME;
    EnemyFacing& facing = enemyFacing_[e.id];
    if (e.x != facing.lastX) {
        facing.facingLeft = e.x < facing.lastX;
        facing.lastX = e.x;
    }
    if (facing.facingLeft && !skull) {
        return static_cast<uint8_t>(e.state | ENEMY_FACING_LEFT_BIT);
    }
    return e.state;
}
void EntityRenderer::animateAnimal(const EntityDTO& e, float now, EntityAnimation& animation) {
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
        animation.drawState = static_cast<uint8_t>(animation.drawState | ANIMAL_FACING_RIGHT);
    }
    const bool walking = now - motion.lastMoved < ANIMAL_STILL_SECONDS;
    animation.frame = walking ? static_cast<int>(now / ANIMAL_FRAME_SECONDS) : 0;
}
void EntityRenderer::animateChest(const EntityDTO& e, float now, EntityAnimation& animation) {
    ChestOpening& opening = chestOpenings_[e.id];
    if (e.state == 0) {
        opening.seenClosed = true;
        opening.openedAt = NOT_OPENED;
        return;
    }
    if (opening.seenClosed && opening.openedAt == NOT_OPENED) {
        opening.openedAt = now;
    }
    animation.chestOpenElapsed = opening.openedAt == NOT_OPENED ? -1.0F : now - opening.openedAt;
    animation.frame = animation.chestOpenElapsed < 0.0F ?
                              CHEST_OPEN_FRAMES - 1 :
                              std::min(static_cast<int>(animation.chestOpenElapsed /
                                                        CHEST_OPEN_FRAME_SECONDS),
                                       CHEST_OPEN_FRAMES - 1);
}
EntityRenderer::EntityAnimation EntityRenderer::animate(const EntityDTO& e, EntityType type,
                                                        float now) {
    EntityAnimation animation;
    animation.drawState = e.state;
    switch (type) {
        case EntityType::ENEMY:
            animation.frame = enemyFrame(e, now);
            animation.drawState = enemyDrawState(e);
            break;
        case EntityType::ANIMAL:
            animateAnimal(e, now, animation);
            break;
        case EntityType::DUNGEON_CHEST:
            animateChest(e, now, animation);
            break;
        default:
            break;
    }
    return animation;
}
void EntityRenderer::renderEntity(SDL2pp::Renderer& renderer, const Camera& camera,
                                  const SDL2pp::Point& viewport, const EntityDTO& e, float now) {
    const EntityType type = static_cast<EntityType>(e.entityType);
    if (type == EntityType::ROCK && e.state == 255) {
        return;
    }
    const EntityAnimation animation = animate(e, type, now);
    const int cacheFrame = animation.frame % ENEMY_FRAME_SLOTS;
    const uint64_t key = (static_cast<uint64_t>(cacheFrame) << 48) |
                         (static_cast<uint64_t>(type) << 40) |
                         (static_cast<uint64_t>(e.subType) << 24) | animation.drawState;
    SDL2pp::Texture* tex = texture(key, [&]() {
        return entityImage(type, e.subType, animation.drawState, animation.frame);
    });
    if (tex == nullptr) {
        return;
    }
    const int screenX = camera.toScreenX(PositionScale::toCells(e.x), viewport.x);
    const int screenY = camera.toScreenY(PositionScale::toCells(e.y), viewport.y);
    const SDL2pp::Point size = entitySize(e, type, camera.tilePx, *tex);
    const int dstY = isCenteredOnCell(type) ? screenY - size.y / 2 :
                                              SpriteAnchor::feetY(screenY, camera.tilePx) - size.y;
    SDL2pp::Rect dst(screenX - size.x / 2, dstY, size.x, size.y);
    if (type == EntityType::DUNGEON_TRAP) {
        extendForFlame(e, camera.tilePx, dst);
    }
    const bool flipped = type == EntityType::DECORATION && e.state == 1 &&
                         e.subType != static_cast<uint16_t>(ItemId::FENCE) &&
                         !isFurniture(e.subType);
    renderer.Copy(*tex, SDL2pp::NullOpt, dst, 0.0, SDL2pp::NullOpt,
                  flipped ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
    if (animation.chestOpenElapsed >= 0.0F && animation.chestOpenElapsed < COIN_SECONDS) {
        drawChestCoin(renderer, camera, dst, animation.chestOpenElapsed, now);
    }
}
void EntityRenderer::renderGroundItem(SDL2pp::Renderer& renderer, const Camera& camera,
                                      const SDL2pp::Point& viewport, const GroundItemDTO& item) {
    const uint64_t key =
            0xA0000000ULL | (static_cast<uint64_t>(item.item.itemId) << 8) | item.item.quality;
    SDL2pp::Texture* tex = texture(key, [&]() { return groundImage(item); });
    if (tex == nullptr) {
        return;
    }
    const int screenX = camera.toScreenX(PositionScale::toCells(item.x), viewport.x);
    const int screenY = camera.toScreenY(PositionScale::toCells(item.y), viewport.y);
    const int size = std::max(8, camera.tilePx * 11 / 20);
    const SDL2pp::Rect dst(screenX - size / 2, SpriteAnchor::feetY(screenY, camera.tilePx) - size,
                           size, size);
    renderer.Copy(*tex, SDL2pp::NullOpt, dst);
    drawQualityBadge(renderer, static_cast<QualityLevel>(item.item.quality), dst, size);
}
void EntityRenderer::render(SDL2pp::Renderer& renderer, const Camera& camera,
                            const SDL2pp::Point& viewport, const std::vector<EntityDTO>& entities,
                            const std::vector<GroundItemDTO>& items) {
    const float now =
            std::chrono::duration<float>(std::chrono::steady_clock::now().time_since_epoch())
                    .count();
    for (const auto& e: entities) {
        renderEntity(renderer, camera, viewport, e, now);
    }
    for (const auto& item: items) {
        renderGroundItem(renderer, camera, viewport, item);
    }
}
void EntityRenderer::reset() {
    deathStart_.clear();
    animalMotion_.clear();
    enemyFacing_.clear();
    chestOpenings_.clear();
}
void EntityRenderer::shutdown() {
    cache_.clear();
    enemyFrames_.clear();
    reset();
}
