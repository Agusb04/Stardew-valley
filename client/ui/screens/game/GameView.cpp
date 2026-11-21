#include "GameView.h"

#include <SDL.h>

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QShowEvent>
#include <QSizePolicy>
#include <QTimer>
#include <algorithm>
#include <cmath>
#include <exception>
#include <memory>
#include <string>
#include <vector>

#include "Camera.h"
#include "SDL2pp/SDL2pp.hh"
#include "common/map/MapSerializer.h"

namespace {

// La carpeta assets: junto al ejecutable (build/assets) o en el directorio actual.
QString findAssetsDir() {
    const QString besideBinary = QCoreApplication::applicationDirPath() + "/assets";
    if (QFileInfo(besideBinary).isDir())
        return besideBinary;
    return QDir::currentPath() + "/assets";
}

// El archivo del mundo: junto al ejecutable (build/maps), en el directorio actual o, para correr
// desde la raíz del repo, en common/map. Devuelve "" si no está en ningún lado.
QString findMapFile(const std::string& mapId) {
    const QString name = QString::fromStdString(mapId) + ".toml";
    const QString candidates[] = {QCoreApplication::applicationDirPath() + "/maps/" + name,
                                  QDir::currentPath() + "/maps/" + name,
                                  QDir::currentPath() + "/common/map/" + name};
    const auto* found = std::find_if(std::begin(candidates), std::end(candidates),
                                     [](const QString& path) { return QFileInfo::exists(path); });
    return found != std::end(candidates) ? *found : QString();
}

}  // namespace

GameView::GameView(QWidget* parent): QWidget(parent), renderTimer_(new QTimer(this)) {
    setAttribute(Qt::WA_NativeWindow);
    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setAutoFillBackground(false);
    setFocusPolicy(Qt::NoFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    renderTimer_->setTimerType(Qt::PreciseTimer);
    renderTimer_->setInterval(16);
    connect(renderTimer_, &QTimer::timeout, this, &GameView::renderFrame);
}

bool GameView::initializeSdl() {
    if (renderer_)
        return true;

    try {
        sdl_ = std::make_unique<SDL2pp::SDL>(SDL_INIT_VIDEO);

        SDL_Window* raw = SDL_CreateWindowFrom(reinterpret_cast<void*>(winId()));
        if (!raw)
            throw SDL2pp::Exception("SDL_CreateWindowFrom");
        window_ = std::make_unique<SDL2pp::Window>(raw);

        try {
            renderer_ = std::make_unique<SDL2pp::Renderer>(*window_, -1, SDL_RENDERER_ACCELERATED);
        } catch (const SDL2pp::Exception&) {
            renderer_ = std::make_unique<SDL2pp::Renderer>(*window_, -1, SDL_RENDERER_SOFTWARE);
        }

        if (!mapRenderer_.load(*renderer_, findAssetsDir()))
            emit errorOccurred("No se pudieron cargar los tiles del mapa (carpeta assets)");
        mapRenderer_.setWorld(world_);
        if (!playerRenderer_.load(*renderer_))
            emit errorOccurred("No se pudo inicializar PlayerRenderer");
        if (!entityRenderer_.load(*renderer_))
            emit errorOccurred("No se pudo inicializar EntityRenderer");
    } catch (const SDL2pp::Exception& e) {
        emit errorOccurred(QString("SDL: %1 (%2)")
                                   .arg(QString::fromStdString(e.GetSDLFunction()),
                                        QString::fromStdString(e.GetSDLError())));
        shutdownSdl();
        return false;
    }
    return true;
}

void GameView::start() {
    if (renderTimer_->isActive())
        return;
    if (width() <= 0 || height() <= 0)
        return;
    if (!initializeSdl())
        return;
    applyViewportSize();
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
    if (!renderer_)
        start();
    applyViewportSize();
}

void GameView::paintEvent(QPaintEvent*) {}

void GameView::applyViewportSize() {
    if (!window_)
        return;
    const double dpr = devicePixelRatioF();
    const SDL2pp::Point target(static_cast<int>(width() * dpr), static_cast<int>(height() * dpr));
    if (target.x <= 0 || target.y <= 0)
        return;
    if (window_->GetSize() != target)
        window_->SetSize(target);
}

void GameView::renderFrame() {
    if (!renderer_)
        return;
    try {
        SDL_PumpEvents();
        applyViewportSize();

        const SDL2pp::Point viewport(width(), height());
        if (viewport.x <= 0 || viewport.y <= 0)
            return;

        renderer_->SetDrawColor(SDL2pp::Color(24, 24, 24, 255));
        renderer_->Clear();

        const PlayerDTO* own = nullptr;
        for (const auto& p: lastSnapshot_.players) {
            if (ownPlayerId_.has_value() && p.id == *ownPlayerId_)
                own = &p;
        }
        // Los renderers de jugadores y entidades anclan el sprite en el centro-abajo del punto
        // (x, y), pero el mapa dibuja cada celda desde su esquina: por eso la cámara de los
        // sprites va media celda más abajo, y la del mapa media celda más a la derecha.
        if (own)
            camera_.centerOn(static_cast<float>(own->x), static_cast<float>(own->y) + 0.5f);

        // Recopilar drawables
        struct Drawable {
            float y;
            int kind;
            const void* ptr;
        };
        std::vector<Drawable> drawables;
        for (const auto& p: lastSnapshot_.players) {
            if (own && (p.zone != own->zone || p.dungeonLevel != own->dungeonLevel))
                continue;
            drawables.push_back({static_cast<float>(p.y), 0, &p});
        }
        for (const auto& e: lastSnapshot_.entities) {
            if (own && (e.zone != own->zone || e.dungeonLevel != own->dungeonLevel))
                continue;
            drawables.push_back({static_cast<float>(e.y), 1, &e});
        }
        for (const auto& it: lastSnapshot_.items) {
            if (own && (it.zone != own->zone || it.dungeonLevel != own->dungeonLevel))
                continue;
            drawables.push_back({static_cast<float>(it.y), 2, &it});
        }
        std::sort(drawables.begin(), drawables.end(),
                  [](const Drawable& a, const Drawable& b) { return a.y < b.y; });

        // Render
        mapRenderer_.render(*renderer_, viewport, camera_.x + 0.5f, camera_.y,
                            own ? static_cast<MapZone>(own->zone) : MapZone::FARM,
                            own ? own->dungeonLevel : 0);

        std::vector<PlayerDTO> visiblePlayers;
        std::vector<EntityDTO> visibleEntities;
        std::vector<GroundItemDTO> visibleItems;
        for (const auto& d: drawables) {
            if (d.kind == 0)
                visiblePlayers.push_back(*static_cast<const PlayerDTO*>(d.ptr));
            if (d.kind == 1)
                visibleEntities.push_back(*static_cast<const EntityDTO*>(d.ptr));
            if (d.kind == 2)
                visibleItems.push_back(*static_cast<const GroundItemDTO*>(d.ptr));
        }
        playerRenderer_.render(*renderer_, camera_, viewport, visiblePlayers, ownPlayerId_);
        entityRenderer_.render(*renderer_, camera_, viewport, visibleEntities, visibleItems);

        renderer_->Present();
    } catch (const SDL2pp::Exception& e) {
        renderTimer_->stop();
        emit errorOccurred(QString("Render: %1").arg(QString::fromStdString(e.GetSDLError())));
    }
}

void GameView::setSnapshot(const Snapshot& snapshot) {
    if (snapshot.tickId <= lastSnapshot_.tickId)
        return;
    if (snapshot.mapId != mapId_)
        loadMap(snapshot.mapId);
    lastSnapshot_ = snapshot;
}

void GameView::loadMap(const std::string& mapId) {
    // Se recuerda el id aunque falle, así no se reintenta (ni se repite el error) en cada snapshot.
    mapId_ = mapId;
    const QString path = findMapFile(mapId);
    if (path.isEmpty()) {
        emit errorOccurred(QString("No se encontró el mapa '%1' (maps/%1.toml)")
                                   .arg(QString::fromStdString(mapId)));
        return;
    }
    try {
        world_ = std::make_shared<const WorldMap>(MapSerializer::load(path.toStdString()));
        mapRenderer_.setWorld(world_);
    } catch (const std::exception& error) {
        emit errorOccurred(QString("No se pudo cargar el mapa '%1': %2")
                                   .arg(QString::fromStdString(mapId), error.what()));
    }
}

void GameView::reset() {
    lastSnapshot_ = Snapshot{};
    mapId_.clear();
    ownPlayerId_.reset();
}

void GameView::setOwnPlayerId(std::optional<uint16_t> id) { ownPlayerId_ = id; }

void GameView::shutdownSdl() {
    renderTimer_->stop();
    mapRenderer_.shutdown();
    playerRenderer_.shutdown();
    entityRenderer_.shutdown();
    renderer_.reset();
    window_.reset();
    sdl_.reset();
}
GameView::~GameView() { shutdownSdl(); }
