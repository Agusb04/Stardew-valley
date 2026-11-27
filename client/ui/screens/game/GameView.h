#ifndef GAME_VIEW_H
#define GAME_VIEW_H


#include <QWidget>
#include <chrono>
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
#include "common/constants/model/PointOfInterest.h"
#include "common/map/MapData.h"
#include "common/snapshots/Snapshot.h"
class QTimer;
class QShowEvent;
class QHideEvent;
class QResizeEvent;
class QPaintEvent;
class QMouseEvent;
class QWheelEvent;
class QPoint;
class QDragEnterEvent;
class QDropEvent;

namespace SDL2pp {
class SDL;
class Window;
class Renderer;
class Texture;
class Point;
}  // namespace SDL2pp

class GameView: public QWidget {
    Q_OBJECT

public:
    explicit GameView(QWidget* parent = nullptr);
    ~GameView() override;

    void start();
    void stop();
    void bindState(const ClientState& state);
    void setLocalMovement(bool moving, bool running);

    // Devuelve el PointOfInterest de un marcador NPC en la celda, si hay uno.
    std::optional<uint8_t> npcPoiAt(uint16_t x, uint16_t y) const;
    bool bedAt(uint16_t x, uint16_t y) const;
    std::shared_ptr<const WorldMap> world() const { return world_; }

    // Olvida la partida anterior (snapshots, mapa y jugador propio).
    void reset();
signals:
    void errorOccurred(const QString& message);
    void tileHovered(uint16_t x, uint16_t y);
    void tileClicked(uint16_t x, uint16_t y, Qt::MouseButton button);
    void slotScrolled(int delta);
    void itemDropped(uint8_t slot, uint16_t x, uint16_t y);

protected:
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private slots:
    void renderFrame();

private:
    bool initializeSdl();
    void shutdownSdl();
    void applyViewportSize();
    // Carga maps/<mapId>.toml (el mismo archivo que usa el servidor).
    void loadMap(const std::string& mapId);
    std::optional<std::pair<uint16_t, uint16_t>> screenToTile(const QPoint& pos) const;

    // SDL
    std::unique_ptr<SDL2pp::SDL> sdl_;
    std::unique_ptr<SDL2pp::Window> window_;
    std::unique_ptr<SDL2pp::Renderer> renderer_;
    std::unique_ptr<SDL2pp::Texture> alertTexture_;

    // Sub-renderers
    Camera camera_;
    bool localMoving_ = false;
    bool localRunning_ = false;
    MapRenderer mapRenderer_;
    PlayerRenderer playerRenderer_;
    EntityRenderer entityRenderer_;
    HudSprite hud_;

    // Qt
    QTimer* renderTimer_ = nullptr;
    std::chrono::steady_clock::time_point lastFrameTime_{};
    bool hasLastFrameTime_ = false;
    // Fundido corto al cambiar de zona para disimular el salto de cámara al cruzar una puerta.
    float zoneFade_ = 0.0F;
    uint8_t lastZone_ = 0;
    uint8_t lastDungeonLevel_ = 0;
    bool hasLastZone_ = false;

    // Estado
    std::shared_ptr<const WorldMap> world_;
    std::string mapId_;
    const ClientState* state_ = nullptr;
    std::optional<std::pair<uint16_t, uint16_t>> hoveredTile_;
};

#endif
