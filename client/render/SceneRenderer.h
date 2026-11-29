#ifndef SCENE_RENDERER_H
#define SCENE_RENDERER_H

#include <QPoint>
#include <QString>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "EntityRenderer.h"
#include "HudSprite.h"
#include "PlayerRenderer.h"
#include "client/game/ClientState.h"
#include "common/map/MapData.h"
#include "render/Camera.h"
#include "render/MapRenderer.h"

namespace SDL2pp {
class Renderer;
class Texture;
class Point;
}  // namespace SDL2pp

// Resultado de un frame: `error` es un mensaje para la UI y `fatal` indica que hay que frenar el
// timer porque el renderer ya no es confiable.
struct RenderOutcome {
    std::optional<QString> error;
    bool fatal = false;
};

// Dibuja el mundo del juego a partir de un snapshot. Sólo recibe lo que
// necesita para renderizar un frame.
class SceneRenderer {
public:
    std::optional<QString> initialize(SDL2pp::Renderer& renderer);
    void shutdown();
    std::optional<QString> loadMap(const std::string& mapId);
    void reset();

    RenderOutcome render(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport,
                         const ClientState& state,
                         const std::optional<std::pair<uint16_t, uint16_t>>& hoveredTile,
                         bool localMoving, bool localRunning, float frameDelta,
                         SDL2pp::Texture* alertTexture);

    const Camera& camera() const { return camera_; }
    std::shared_ptr<const WorldMap> world() const { return world_; }

    // Sangre anunciada por el servidor: se dibuja en el suelo 6 segundos y desaparece.
    void addBlood(float x, float y, uint8_t zone, uint8_t level);

private:
    enum class DrawableKind : uint8_t { PLAYER, ENTITY, GROUND_ITEM, SPRITE };
    struct Drawable {
        int layer;  // 0 = suelo (trampas, cofres, items), 1 = actores
        float y;
        DrawableKind kind;
        const void* ptr;
    };

    void updateZoneFade(const PlayerDTO* own);
    void updateCamera(const PlayerDTO* own, const Zone* currentZone, const SDL2pp::Point& viewport);
    std::vector<Drawable> collectDrawables(const ClientState& state, const PlayerDTO* own,
                                           MapZone drawZone, uint8_t drawLevel) const;
    struct BloodMark {
        float x{0.0F};
        float y{0.0F};
        uint8_t zone{0};
        uint8_t level{0};
        float remaining{6.0F};
    };

    void drawBlood(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport, MapZone zone,
                   uint8_t level, float frameDelta);
    void drawHoveredTile(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport,
                         const std::pair<uint16_t, uint16_t>& hoveredTile);
    void drawDrawables(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport,
                       const ClientState& state, const PlayerDTO* own,
                       const std::vector<Drawable>& drawables, bool localMoving, bool localRunning,
                       float frameDelta);
    void drawAlerts(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport,
                    const ClientState& state, const PlayerDTO& own, SDL2pp::Texture& alertTexture);
    void drawNightOverlay(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport,
                          const ClientState& state);
    void drawHud(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport,
                 const ClientState& state, const PlayerDTO& own);
    void drawZoneFade(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport, float frameDelta);

    Camera camera_;
    MapRenderer mapRenderer_;
    PlayerRenderer playerRenderer_;
    EntityRenderer entityRenderer_;
    HudSprite hud_;
    std::shared_ptr<const WorldMap> world_;
    std::string mapId_;
    float zoneFade_ = 0.0F;
    uint8_t lastZone_ = 0;
    uint8_t lastDungeonLevel_ = 0;
    bool hasLastZone_ = false;
    std::vector<BloodMark> blood_;
};

#endif  // SCENE_RENDERER_H
