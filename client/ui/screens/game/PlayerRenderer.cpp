#include "PlayerRenderer.h"

#include <QColor>
#include <QFont>
#include <QImage>
#include <QPainter>
#include <QPoint>
#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "TextureCache.h"
#include "ui/screens/joinGame/CharacterConfig.h"

namespace {
constexpr float FRAME_SECONDS = 0.10F;
constexpr float SNAPSHOT_TICK_SECONDS = 0.005F;  // TICK_DURATION del GameLoop del servidor
constexpr float STOP_DELAY_SECONDS = 0.25F;
constexpr int WALK_FRAMES = 4;
}  // namespace

bool PlayerRenderer::load(SDL2pp::Renderer& renderer) {
    renderer_ = &renderer;
    return true;
}

SDL2pp::Texture* PlayerRenderer::spriteFor(const PlayerDTO& player, int frame,
                                           uint16_t heldItemId) {
    const CharacterAppearance& a = player.appearance;

    // Empaquetado compacto: caben color de pelo, frame y objeto en 64 bits sin solapes.
    uint64_t key = a.skinIndex & 0x7;
    key |= static_cast<uint64_t>(a.hairIndex & 0x7F) << 3;
    key |= static_cast<uint64_t>(a.hairColorIndex & 0x7) << 10;
    key |= static_cast<uint64_t>(a.shirtIndex & 0x7F) << 13;
    key |= static_cast<uint64_t>(a.pantsIndex & 0xF) << 20;
    key |= static_cast<uint64_t>(a.hatIndex & 0x7F) << 24;
    key |= static_cast<uint64_t>(a.accessoryIndex & 0x1F) << 31;
    key |= static_cast<uint64_t>(player.direction & 0x3) << 36;
    key |= static_cast<uint64_t>(frame & 0x3) << 38;
    key |= static_cast<uint64_t>(heldItemId & 0x3FF) << 40;


    return cache_.get(key, [&]() -> std::unique_ptr<SDL2pp::Texture> {
        CharacterConfig config;
        config.name = QString::fromStdString(player.name);
        config.skinIndex = a.skinIndex;
        config.hairIndex = a.hairIndex;
        config.hairColorIndex = a.hairColorIndex;
        config.shirtIndex = a.shirtIndex;
        config.pantsIndex = a.pantsIndex;
        config.hatIndex = a.hatIndex;
        config.accessoryIndex = a.accessoryIndex;

        const QPixmap composed = characterRenderer_.compose(
                config, static_cast<Direction>(player.direction), frame, heldItemId);

        return textureFromImage(*renderer_, composed.toImage());
    });
}

SDL2pp::Texture* PlayerRenderer::nameTexture(const PlayerDTO& player) {
    const uint64_t key = std::hash<std::string>{}(player.name);
    return nameCache_.get(key, [&]() -> std::unique_ptr<SDL2pp::Texture> {
        QImage image(128, 18, QImage::Format_ARGB32);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        painter.setFont(QFont("Sans", 10, QFont::Bold));
        const QString name = QString::fromStdString(player.name);
        const QRect rect(0, 0, 128, 18);
        painter.setPen(Qt::black);
        for (const QPoint& offset: {QPoint(1, 0), QPoint(-1, 0), QPoint(0, 1), QPoint(0, -1)}) {
            painter.drawText(rect.translated(offset), Qt::AlignCenter, name);
        }
        painter.setPen(Qt::white);
        painter.drawText(rect, Qt::AlignCenter, name);
        painter.end();
        return textureFromImage(*renderer_, image);
    });
}

int PlayerRenderer::advanceFrame(const PlayerDTO& player, uint32_t tickId, bool moving,
                                 bool running) {
    AnimationState& state = animations_[player.id];

    // El jugador propio usa el estado del teclado: el DTO llega truncado a celdas enteras
    // y cambia recién cada ~200 ms, así que no sirve para detectar "estoy caminando".
    const uint32_t ticks = tickId > state.lastTick ? tickId - state.lastTick : 0;
    const float dt = moving ? 0.016F : std::min(ticks * SNAPSHOT_TICK_SECONDS, 0.1F);
    state.lastTick = tickId;

    const bool moved = player.x != state.x || player.y != state.y;
    if (moved) {
        state.x = player.x;
        state.y = player.y;
        state.idleTime = 0.0F;
    } else if (!moving) {
        state.idleTime += dt;
    }

    if (!moving && state.idleTime > STOP_DELAY_SECONDS) {
        state.frame = 0;
        state.elapsed = 0.0F;
        return 0;
    }

    const float interval = running ? FRAME_SECONDS * 0.7F : FRAME_SECONDS;
    state.elapsed += dt;
    if (state.elapsed >= interval) {
        state.elapsed -= interval;
        state.frame = (state.frame + 1) % WALK_FRAMES;
    }
    return state.frame;
}

void PlayerRenderer::render(SDL2pp::Renderer& renderer, const Camera& camera,
                            const SDL2pp::Point& viewport, const std::vector<PlayerDTO>& players,
                            const std::optional<uint16_t>& ownId, uint16_t heldItemId,
                            uint32_t tickId, bool localMoving, bool localRunning) {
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
        // Interpolación visual: los snapshots llegan a 5 celdas/s y el DTO trunca a enteros.
        AnimationState& anim = animations_[p->id];
        if (!anim.initialized) {
            anim.renderX = static_cast<float>(p->x);
            anim.renderY = static_cast<float>(p->y);
            anim.initialized = true;
        } else {
            constexpr float SMOOTHING = 0.35F;
            anim.renderX += (static_cast<float>(p->x) - anim.renderX) * SMOOTHING;
            anim.renderY += (static_cast<float>(p->y) - anim.renderY) * SMOOTHING;
        }
        const int screenX = camera.toScreenX(anim.renderX, viewport.x);
        const int screenY = camera.toScreenY(anim.renderY, viewport.y);

        const bool isOwn = ownId.has_value() && p->id == *ownId;
        const int frame = advanceFrame(*p, tickId, isOwn && localMoving, isOwn && localRunning);
        SDL2pp::Texture* texture = spriteFor(*p, frame, heldItemId);
        if (!texture)
            continue;

        const int drawW = (CharacterRenderer::FRAME_WIDTH * camera.tilePx) / 16;
        const int drawH = (CharacterRenderer::FRAME_HEIGHT * camera.tilePx) / 16;
        SDL2pp::Rect dst(screenX - drawW / 2, screenY - drawH + camera.tilePx, drawW, drawH);
        renderer.Copy(*texture, SDL2pp::NullOpt, dst);

        SDL2pp::Texture* label = nameTexture(*p);
        if (label != nullptr) {
            renderer.Copy(*label, SDL2pp::NullOpt,
                          SDL2pp::Rect(screenX - label->GetWidth() / 2, dst.y - 16,
                                       label->GetWidth(), label->GetHeight()));
        }
    }
}

void PlayerRenderer::shutdown() {
    cache_.clear();
    nameCache_.clear();
    animations_.clear();
}
