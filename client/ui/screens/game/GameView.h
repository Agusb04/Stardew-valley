#ifndef GAME_VIEW_H
#define GAME_VIEW_H


#include <QWidget>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "Camera.h"
#include "EntityRenderer.h"
#include "MapRenderer.h"
#include "PlayerRenderer.h"
#include "common/map/MapData.h"
#include "common/snapshots/Snapshot.h"

class QTimer;
class QShowEvent;
class QHideEvent;
class QResizeEvent;
class QPaintEvent;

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
    void setSnapshot(const Snapshot& snapshot);
    void setOwnPlayerId(std::optional<uint16_t> id);
    // Olvida la partida anterior (snapshots, mapa y jugador propio).
    void reset();

signals:
    void errorOccurred(const QString& message);

protected:
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private slots:
    void renderFrame();

private:
    bool initializeSdl();
    void shutdownSdl();
    void applyViewportSize();
    // Carga maps/<mapId>.toml (el mismo archivo que usa el servidor).
    void loadMap(const std::string& mapId);

    // SDL
    std::unique_ptr<SDL2pp::SDL> sdl_;
    std::unique_ptr<SDL2pp::Window> window_;
    std::unique_ptr<SDL2pp::Renderer> renderer_;

    // Sub-renderers
    Camera camera_;
    MapRenderer mapRenderer_;
    PlayerRenderer playerRenderer_;
    EntityRenderer entityRenderer_;

    // Qt
    QTimer* renderTimer_ = nullptr;

    // Estado
    Snapshot lastSnapshot_;
    std::optional<uint16_t> ownPlayerId_;
    std::shared_ptr<const WorldMap> world_;
    std::string mapId_;
};

#endif
