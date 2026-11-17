#include "EntityRenderer.h"

#include <memory>
#include <vector>

#include "TextureCache.h"
#include "common/constants/model/EntityType.h"
#include "common/snapshots/EntityDTO.h"
#include "common/snapshots/GroundItemDTO.h"

static std::unique_ptr<SDL2pp::Texture> textureFromImage(SDL2pp::Renderer& renderer,
                                                         const QImage& image) {
    const QImage rgba = image.convertToFormat(QImage::Format_RGBA8888);
    SDL2pp::Surface surface(const_cast<uchar*>(rgba.constBits()), rgba.width(), rgba.height(), 32,
                            rgba.bytesPerLine(), 0x000000ffu, 0x0000ff00u, 0x00ff0000u,
                            0xff000000u);
    auto texture = std::make_unique<SDL2pp::Texture>(renderer, surface);
    texture->SetBlendMode(SDL_BLENDMODE_BLEND);
    return texture;
}

bool EntityRenderer::load(SDL2pp::Renderer& renderer) {
    renderer_ = &renderer;
    return true;
}

QImage EntityRenderer::loadEntityImage(EntityType type, uint8_t /*subType*/, uint8_t /*state*/) {
    switch (type) {
        case EntityType::CROP:
            return QImage("assets/Farm/Crops/Spring Crops.png");
        case EntityType::ROCK:
            return QImage("assets/Misc/rock.png");
        case EntityType::CHEST:
            return QImage("assets/Caverns/items and trap_animation/chest/chest_1.png");
        case EntityType::ANIMAL:
            return QImage("assets/Farm/Animals/Chicken Red.png");
        case EntityType::ENEMY:
            return QImage("assets/Caverns/Enemies/Skeleton/V1/enemies-skeleton1_idle.png");
    }
    return QImage();
}

SDL2pp::Texture* EntityRenderer::entityTexture(EntityType type, uint8_t subType, uint8_t state) {
    uint64_t key = static_cast<uint64_t>(type);
    key |= static_cast<uint64_t>(subType) << 8;
    key |= static_cast<uint64_t>(state) << 16;

    return cache_.get(key, [&]() -> std::unique_ptr<SDL2pp::Texture> {
        QImage image = loadEntityImage(type, subType, state);
        if (image.isNull())
            return nullptr;
        return textureFromImage(*renderer_, image);
    });
}

void EntityRenderer::render(SDL2pp::Renderer& renderer, const Camera& camera,
                            const SDL2pp::Point& viewport, const std::vector<EntityDTO>& entities,
                            const std::vector<GroundItemDTO>& items) {
    for (const auto& e: entities) {
        SDL2pp::Texture* tex =
                entityTexture(static_cast<EntityType>(e.entityType), e.subType, e.state);
        if (!tex)
            continue;

        const int screenX = camera.toScreenX(static_cast<float>(e.x), viewport.x);
        const int screenY = camera.toScreenY(static_cast<float>(e.y), viewport.y);

        int drawW = 32, drawH = 32;
        if (static_cast<EntityType>(e.entityType) == EntityType::CROP) {
            drawW = 32;
            drawH = 64;
        }
        if (static_cast<EntityType>(e.entityType) == EntityType::ENEMY) {
            drawW = 64;
            drawH = 64;
        }

        SDL2pp::Rect dst(screenX - drawW / 2, screenY - drawH + 32, drawW, drawH);
        renderer.Copy(*tex, SDL2pp::NullOpt, dst);
    }

    // Ítems del suelo
    renderer.SetDrawColor(SDL2pp::Color(200, 180, 60, 255));
    for (const auto& item: items) {
        const int screenX = camera.toScreenX(static_cast<float>(item.x), viewport.x);
        const int screenY = camera.toScreenY(static_cast<float>(item.y), viewport.y);
        renderer.FillRect(SDL2pp::Rect(screenX - 8, screenY - 8, 16, 16));
    }
}

void EntityRenderer::shutdown() { cache_.clear(); }
