#include "PlayerRenderer.h"

#include <algorithm>
#include <memory>
#include <vector>

#include "TextureCache.h"
#include "ui/screens/joinGame/CharacterConfig.h"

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
    const auto ownIt = std::find_if(
            players.begin(), players.end(),
            [&ownId](const PlayerDTO& player) { return ownId.has_value() && player.id == *ownId; });
    const PlayerDTO* own = ownIt != players.end() ? &(*ownIt) : nullptr;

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

        const int drawW = (CharacterRenderer::FRAME_WIDTH * camera.tilePx) / 16;
        const int drawH = (CharacterRenderer::FRAME_HEIGHT * camera.tilePx) / 16;
        SDL2pp::Rect dst(screenX - drawW / 2, screenY - drawH + camera.tilePx, drawW, drawH);
        renderer.Copy(*texture, SDL2pp::NullOpt, dst);
    }
}

void PlayerRenderer::shutdown() { cache_.clear(); }
