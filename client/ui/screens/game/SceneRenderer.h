#ifndef SCENE_RENDERER_H
#define SCENE_RENDERER_H

#include <QPoint>
#include <QString>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "Camera.h"
#include "EntityRenderer.h"
#include "HudSprite.h"
#include "MapRenderer.h"
#include "PlayerRenderer.h"
#include "client/game/ClientState.h"
#include "common/map/MapData.h"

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

private:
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
};

#endif  // SCENE_RENDERER_H
