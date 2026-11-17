#include "PlayerRenderer.h"

#include <algorithm>
#include <memory>
#include <vector>

#include "TextureCache.h"
#include "ui/screens/joinGame/CharacterConfig.h"

// Helper compartido (copiar de GameView.cpp namespace anónimo)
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

bool PlayerRenderer::load(SDL2pp::Renderer& renderer) {
    renderer_ = &renderer;
    return true;
}

SDL2pp::Texture* PlayerRenderer::spriteFor(const PlayerDTO& player) {
    const CharacterAppearance& a = player.appearance;

    uint64_t key = a.skinIndex;
    key |= static_cast<uint64_t>(a.hairIndex) << 8;
    key |= static_cast<uint64_t>(a.shirtIndex) << 16;
    key |= static_cast<uint64_t>(a.pantsIndex) << 24;
    key |= static_cast<uint64_t>(a.hatIndex) << 32;
    key |= static_cast<uint64_t>(a.accessoryIndex) << 40;
    key |= static_cast<uint64_t>(player.direction) << 48;

    return cache_.get(key, [&]() -> std::unique_ptr<SDL2pp::Texture> {
        CharacterConfig config;
        config.name = QString::fromStdString(player.name);
        config.skinIndex = a.skinIndex;
        config.hairIndex = a.hairIndex;
        config.shirtIndex = a.shirtIndex;
        config.pantsIndex = a.pantsIndex;
        config.hatIndex = a.hatIndex;
        config.accessoryIndex = a.accessoryIndex;

        const QPixmap composed =
                characterRenderer_.compose(config, static_cast<Direction>(player.direction));

        return textureFromImage(*renderer_, composed.toImage());
    });
}

void PlayerRenderer::render(SDL2pp::Renderer& renderer, const Camera& camera,
                            const SDL2pp::Point& viewport, const std::vector<PlayerDTO>& players,
                            const std::optional<uint16_t>& ownId) {
    // Filtrar por zona/nivel del jugador propio
    const PlayerDTO* own = nullptr;
    for (const auto& p: players) {
        if (ownId.has_value() && p.id == *ownId)
            own = &p;
    }

    std::vector<const PlayerDTO*> ordered;
    for (const auto& p: players) {
        if (own && (p.zone != own->zone || p.dungeonLevel != own->dungeonLevel))
            continue;
        ordered.push_back(&p);
    }
    std::sort(ordered.begin(), ordered.end(),
              [](const PlayerDTO* a, const PlayerDTO* b) { return a->y < b->y; });

    for (const PlayerDTO* p: ordered) {
        const int screenX = camera.toScreenX(static_cast<float>(p->x), viewport.x);
        const int screenY = camera.toScreenY(static_cast<float>(p->y), viewport.y);

        SDL2pp::Texture* texture = spriteFor(*p);
        if (!texture)
            continue;

        constexpr int drawW = CharacterRenderer::FRAME_WIDTH * 2;
        constexpr int drawH = CharacterRenderer::FRAME_HEIGHT * 2;
        SDL2pp::Rect dst(screenX - drawW / 2, screenY - drawH + 32, drawW, drawH);
        renderer.Copy(*texture, SDL2pp::NullOpt, dst);
    }
}

void PlayerRenderer::shutdown() { cache_.clear(); }
