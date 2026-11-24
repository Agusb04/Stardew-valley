#include "EntityRenderer.h"

#include <QImage>
#include <algorithm>
#include <cstdint>
#include <memory>
#include <vector>

#include "TextureCache.h"
#include "common/constants/model/AnimalType.h"
#include "common/constants/model/CropSpecies.h"
#include "common/constants/model/EnemyType.h"
#include "common/constants/model/EntityType.h"
#include "common/constants/model/MineralType.h"
#include "common/snapshots/PositionScale.h"
#include "server/constants/model/CropState.h"
#include "server/model/items/ItemId.h"

namespace {

constexpr const char* CROPS_SHEET = "assets/Farm/Crops/Spring Crops.png";
constexpr const char* ORE_SHEET = "assets/Caverns/Mining/ore.png";
constexpr const char* COW_IMAGE = "assets/Farm/Animals/Female Cow Brown.png";
constexpr const char* CHICKEN_IMAGE = "assets/Farm/Animals/Chicken Red.png";
constexpr const char* MILK_IMAGE = "assets/Farm/Animals/milk.png";
constexpr const char* EGG_IMAGE = "assets/Farm/Animals/egg.png";
constexpr const char* SKELETON_IDLE =
        "assets/Caverns/Enemies/Skeleton/V1/enemies-skeleton1_idle.png";
constexpr const char* ORC_IDLE = "assets/Caverns/Enemies/Orcs/Orc_Idle.png";
constexpr const char* VAMPIRE_IDLE = "assets/Caverns/Enemies/Vampire/enemies-vampire_idle.png";
constexpr const char* SKULL_IDLE = "assets/Caverns/Enemies/Skull/Idle/v1/skull_v1_1.png";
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

QImage EntityRenderer::entityImage(EntityType type, uint8_t subType, uint8_t state) const {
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
            const QImage ore = loadImage(ORE_SHEET);
            return crop(ore, 3 * ORE_FRAME_W, oreRow(subType) * ORE_FRAME_H, ORE_FRAME_W,
                        ORE_FRAME_H);
        }
        case EntityType::ENEMY:
            switch (static_cast<EnemyType>(subType)) {
                case EnemyType::ORC:
                    return crop(loadImage(ORC_IDLE), 32, 25, 32, 50);
                case EnemyType::VAMPIRE_MALE:
                case EnemyType::VAMPIRE_FEMALE:
                    return crop(loadImage(VAMPIRE_IDLE), 0, 0, 16, 32);
                case EnemyType::SKULL_BLUE_FLAME:
                case EnemyType::SKULL_GREEN_FLAME:
                    return loadImage(SKULL_IDLE);
                case EnemyType::SKELETON:
                default:
                    return crop(loadImage(SKELETON_IDLE), 0, 0, 16, 32);
            }
        case EntityType::CHEST:
            return loadImage(CHEST_IMAGE);
        case EntityType::DECORATION:
            return loadImage(decorationImage(subType));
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
    for (const auto& e: entities) {
        const EntityType type = static_cast<EntityType>(e.entityType);
        const uint64_t key = (static_cast<uint64_t>(type) << 24) |
                             (static_cast<uint64_t>(e.subType) << 16) | e.state;
        SDL2pp::Texture* tex = texture(key, entityImage(type, e.subType, e.state));
        if (tex == nullptr) {
            continue;
        }

        const int screenX = camera.toScreenX(PositionScale::toCells(e.x), viewport.x);
        const int screenY = camera.toScreenY(PositionScale::toCells(e.y), viewport.y);

        int drawW = camera.tilePx;
        int drawH = camera.tilePx * 2;
        if (type == EntityType::ANIMAL || type == EntityType::ROCK || type == EntityType::CHEST ||
            type == EntityType::DECORATION) {
            drawW = camera.tilePx * 2;
            drawH = camera.tilePx * 2;
        } else if (type == EntityType::ENEMY) {
            drawW = camera.tilePx * 2;
            drawH = camera.tilePx * 3;
        }

        SDL2pp::Rect dst(screenX - drawW / 2, screenY - drawH + camera.tilePx, drawW, drawH);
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
        renderer.Copy(*tex, SDL2pp::NullOpt,
                      SDL2pp::Rect(screenX - size / 2, screenY - size + camera.tilePx, size, size));
    }
}

void EntityRenderer::shutdown() { cache_.clear(); }
