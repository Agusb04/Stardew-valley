#include "ui/game/GameView.h"

#include <QApplication>
#include <QDrag>
#include <QMimeData>
#include <QTimer>
#include <QWheelEvent>
#include <memory>

#include "render/RenderContext.h"
#include "render/SceneRenderer.h"
#include "render/sprites/DragPayload.h"
#include "ui/game/GameWorldQueries.h"
#include "ui/widgets/QtCompat.h"

GameView::GameView(QWidget* parent):
        QWidget(parent),
        context_(std::make_unique<RenderContext>()),
        scene_(std::make_unique<SceneRenderer>()),
        renderTimer_(new QTimer(this)) {
    setAttribute(Qt::WA_NativeWindow);
    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setAutoFillBackground(false);
    setFocusPolicy(Qt::NoFocus);
    setMouseTracking(true);
    setAcceptDrops(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    renderTimer_->setTimerType(Qt::PreciseTimer);
    renderTimer_->setInterval(16);
    connect(renderTimer_, &QTimer::timeout, this, &GameView::renderFrame);
}

GameView::~GameView() {
    renderTimer_->stop();
    scene_->shutdown();
    context_->shutdown();
}

bool GameView::initialize() {
    if (context_->ready()) {
        return true;
    }
    QString error;
    if (!context_->initialize(winId(), width(), height(), devicePixelRatioF(), &error)) {
        emit errorOccurred(error);
        return false;
    }
    if (const auto sceneError = scene_->initialize(*context_->renderer()); sceneError.has_value()) {
        emit errorOccurred(*sceneError);
    }
    return true;
}

void GameView::start() {
    if (renderTimer_->isActive()) {
        return;
    }
    if (width() <= 0 || height() <= 0) {
        return;
    }
    if (!initialize()) {
        return;
    }
    context_->resize(width(), height(), devicePixelRatioF());
    renderTimer_->start();
}

void GameView::stop() { renderTimer_->stop(); }

void GameView::showEvent(QShowEvent* e) {
    QWidget::showEvent(e);
    start();
}

void GameView::hideEvent(QHideEvent* e) {
    stop();
    QWidget::hideEvent(e);
}

void GameView::resizeEvent(QResizeEvent* e) {
    QWidget::resizeEvent(e);
    if (!context_->ready()) {
        start();
    }
    context_->resize(width(), height(), devicePixelRatioF());
}

void GameView::paintEvent(QPaintEvent*) {}

std::optional<std::pair<uint16_t, uint16_t>> GameView::screenToTile(const QPoint& pos) const {
    return GameWorldQueries::screenToTile(pos, scene_->camera(), state_, width(), height());
}

void GameView::mousePressEvent(QMouseEvent* event) {
    const QPoint pos = mouseEventPosition(*event);
    if (event->button() == Qt::LeftButton) {
        dragOrigin_ = pos;
    }
    const auto tile = screenToTile(pos);
    if (tile.has_value()) {
        emit tileClicked(tile->first, tile->second, event->button());
    }
}

void GameView::mouseMoveEvent(QMouseEvent* event) {
    const QPoint pos = mouseEventPosition(*event);
    hoveredTile_ = screenToTile(pos);
    if (hoveredTile_.has_value()) {
        emit tileHovered(hoveredTile_->first, hoveredTile_->second);
    }
    if (!dragOrigin_.has_value() || !(event->buttons() & Qt::LeftButton) ||
        (pos - *dragOrigin_).manhattanLength() < QApplication::startDragDistance()) {
        return;
    }
    const auto originTile = screenToTile(*dragOrigin_);
    dragOrigin_.reset();
    if (!originTile.has_value()) {
        return;
    }
    const EntityDTO* placed = decorationAt(originTile->first, originTile->second);
    if (placed == nullptr) {
        return;
    }
    auto* drag = new QDrag(this);
    auto* mime = new QMimeData();
    mime->setData(DragPayload::decorationMime(),
                  DragPayload::encodePlacedObject({placed->id, placed->entityType}));
    drag->setMimeData(mime);
    emit dragStarted();
    drag->exec(Qt::CopyAction);
}

void GameView::mouseReleaseEvent(QMouseEvent* event) {
    dragOrigin_.reset();
    QWidget::mouseReleaseEvent(event);
}

void GameView::wheelEvent(QWheelEvent* event) {
    emit slotScrolled(event->angleDelta().y() > 0 ? 1 : -1);
}

void GameView::dragEnterEvent(QDragEnterEvent* event) {
    const QMimeData* mime = event->mimeData();
    if (mime->hasFormat(DragPayload::playerSlotMime()) ||
        mime->hasFormat(DragPayload::decorationMime())) {
        event->acceptProposedAction();
    }
}

void GameView::dropEvent(QDropEvent* event) {
    const auto tile = screenToTile(dropEventPosition(*event));
    if (tile.has_value()) {
        const auto placed = DragPayload::decodePlacedObject(event->mimeData());
        if (placed.has_value()) {
            emit decorationMoveRequested(placed->id, placed->type, tile->first, tile->second);
        } else {
            const auto slot =
                    DragPayload::decodePlayerSlot(event->mimeData(), DragPayload::HOTBAR_SLOTS);
            if (slot.has_value()) {
                emit itemDropped(*slot, tile->first, tile->second);
            }
        }
    }
    event->acceptProposedAction();
}

bool GameView::bedAt(uint16_t x, uint16_t y) const {
    return GameWorldQueries::bedAt(state_, scene_->world(), x, y);
}

const EntityDTO* GameView::decorationAt(uint16_t x, uint16_t y) const {
    return GameWorldQueries::decorationAt(state_, x, y);
}

void GameView::addBlood(float x, float y, uint8_t zone, uint8_t level) {
    scene_->addBlood(x, y, zone, level);
}

std::optional<uint8_t> GameView::npcPoiAt(uint16_t x, uint16_t y) const {
    return GameWorldQueries::npcPoiAt(state_, scene_->world(), x, y);
}

std::shared_ptr<const WorldMap> GameView::world() const { return scene_->world(); }

void GameView::renderFrame() {
    if (!context_->ready() || state_ == nullptr) {
        return;
    }
    context_->pumpEvents();
    const SDL2pp::Point viewport(width(), height());
    if (viewport.x <= 0 || viewport.y <= 0) {
        return;
    }

    const auto frameNow = std::chrono::steady_clock::now();
    float frameDelta = 0.0F;
    if (hasLastFrameTime_) {
        frameDelta = std::chrono::duration<float>(frameNow - lastFrameTime_).count();
    }
    lastFrameTime_ = frameNow;
    hasLastFrameTime_ = true;
    // Un frame largo (alt-tab, resize) no debe adelantar la animación de golpe.
    frameDelta = std::clamp(frameDelta, 0.0F, 0.1F);

    const RenderOutcome outcome =
            scene_->render(*context_->renderer(), viewport, *state_, hoveredTile_, localMoving_,
                           localRunning_, frameDelta, context_->alertTexture());
    if (outcome.error.has_value()) {
        emit errorOccurred(*outcome.error);
    }
    if (outcome.fatal) {
        renderTimer_->stop();
    }
}

void GameView::bindState(const ClientState& state) { state_ = &state; }

void GameView::setLocalMovement(bool moving, bool running) {
    localMoving_ = moving;
    localRunning_ = running;
}

void GameView::reset() {
    scene_->reset();
    hasLastFrameTime_ = false;
    localMoving_ = false;
    localRunning_ = false;
    hoveredTile_.reset();
}
