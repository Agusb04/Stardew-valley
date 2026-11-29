#ifndef GAME_VIEW_H
#define GAME_VIEW_H

#include <QPoint>
#include <QWidget>
#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>

class QTimer;
class QShowEvent;
class QHideEvent;
class QResizeEvent;
class QPaintEvent;
class QMouseEvent;
class QWheelEvent;
struct EntityDTO;
class QPoint;
class QDragEnterEvent;
class QDropEvent;
class ClientState;
class WorldMap;
class RenderContext;
class SceneRenderer;

// Fachada Qt: ciclo de vida del widget, eventos de entrada y señales. El render y las consultas
// del mundo viven en collaborators con una única responsabilidad.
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
    const EntityDTO* decorationAt(uint16_t x, uint16_t y) const;
    void addBlood(float x, float y, uint8_t zone, uint8_t level);
    std::shared_ptr<const WorldMap> world() const;

    // Olvida la partida anterior (snapshots, mapa y jugador propio).
    void reset();
signals:
    void errorOccurred(const QString& message);
    void tileHovered(uint16_t x, uint16_t y);
    void tileClicked(uint16_t x, uint16_t y, Qt::MouseButton button);
    void slotScrolled(int delta);
    void itemDropped(uint8_t slot, uint16_t x, uint16_t y);
    void decorationMoveRequested(uint16_t objectId, uint8_t objectType, uint16_t x, uint16_t y);
    void objectPickupRequested(uint16_t objectId, uint8_t objectType);
    // QDrag::exec bloquea el event loop: el cliente debe soltar el input antes de entrar.
    void dragStarted();

protected:
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private slots:
    void renderFrame();

private:
    bool initialize();
    std::optional<std::pair<uint16_t, uint16_t>> screenToTile(const QPoint& pos) const;

    std::unique_ptr<RenderContext> context_;
    std::unique_ptr<SceneRenderer> scene_;
    QTimer* renderTimer_ = nullptr;
    std::chrono::steady_clock::time_point lastFrameTime_{};
    bool hasLastFrameTime_ = false;
    bool localMoving_ = false;
    bool localRunning_ = false;
    const ClientState* state_ = nullptr;
    std::optional<std::pair<uint16_t, uint16_t>> hoveredTile_;
    std::optional<QPoint> dragOrigin_;
};

#endif  // GAME_VIEW_H
