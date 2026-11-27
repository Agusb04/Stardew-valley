#include "GameView.h"

#include <SDL.h>

#include <QCoreApplication>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileInfo>
#include <QImage>
#include <QMimeData>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QShowEvent>
#include <QSizePolicy>
#include <QTimer>
#include <QWheelEvent>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <exception>
#include <iterator>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "Camera.h"
#include "SDL2pp/SDL2pp.hh"
#include "TextureCache.h"
#include "common/constants/model/EntityType.h"
#include "common/map/MapSerializer.h"
#include "common/snapshots/PositionScale.h"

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
    setMouseTracking(true);
    setAcceptDrops(true);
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
        const QImage alert = QImage("assets/Misc/expression_alerted.png")
                                     .scaled(16, 16, Qt::KeepAspectRatio, Qt::FastTransformation);
        alertTexture_ = textureFromImage(*renderer_, alert);
        hud_.load(*renderer_);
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

std::optional<std::pair<uint16_t, uint16_t>> GameView::screenToTile(const QPoint& pos) const {
    if (state_ == nullptr || state_->ownPlayer() == nullptr) {
        return std::nullopt;
    }
    const float tile = static_cast<float>(MapRenderer::CELL_PX);
    const int x = static_cast<int>(std::floor((pos.x() - width() / 2) / tile + camera_.x));
    const int y = static_cast<int>(std::floor((pos.y() - height() / 2) / tile + camera_.y));
    if (x < 0 || y < 0) {
        return std::nullopt;
    }
    return std::make_pair(static_cast<uint16_t>(x), static_cast<uint16_t>(y));
}

void GameView::mousePressEvent(QMouseEvent* event) {
    const auto tile = screenToTile(event->position().toPoint());
    if (tile.has_value()) {
        emit tileClicked(tile->first, tile->second, event->button());
    }
}

void GameView::mouseMoveEvent(QMouseEvent* event) {
    hoveredTile_ = screenToTile(event->position().toPoint());
    if (hoveredTile_.has_value()) {
        emit tileHovered(hoveredTile_->first, hoveredTile_->second);
    }
}

void GameView::wheelEvent(QWheelEvent* event) {
    emit slotScrolled(event->angleDelta().y() > 0 ? 1 : -1);
}

void GameView::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasFormat(QStringLiteral("application/x-tp-slot"))) {
        event->acceptProposedAction();
    }
}

void GameView::dropEvent(QDropEvent* event) {
    bool validSlot = false;
    const int slot =
            event->mimeData()->data(QStringLiteral("application/x-tp-slot")).toInt(&validSlot);
    const auto tile = screenToTile(event->position().toPoint());
    if (validSlot && slot >= 0 && slot < 9 && tile.has_value()) {
        emit itemDropped(static_cast<uint8_t>(slot), tile->first, tile->second);
    }
    event->acceptProposedAction();
}

bool GameView::bedAt(uint16_t x, uint16_t y) const {
    const PlayerDTO* self = state_ != nullptr ? state_->ownPlayer() : nullptr;
    if (self == nullptr || world_ == nullptr) {
        return false;
    }
    const Zone* zone = world_->findZone(static_cast<MapZone>(self->zone), self->dungeonLevel);
    if (zone == nullptr) {
        return false;
    }
    // La cama ocupa más de una celda en el sprite: se acepta un margen de una celda.
    return std::any_of(zone->markers.begin(), zone->markers.end(), [x, y](const Marker& marker) {
        return marker.type == MarkerType::BED &&
               std::abs(marker.x - static_cast<int32_t>(x)) <= 1 &&
               std::abs(marker.y - static_cast<int32_t>(y)) <= 1;
    });
}

std::optional<uint8_t> GameView::npcPoiAt(uint16_t x, uint16_t y) const {
    const PlayerDTO* self = state_ != nullptr ? state_->ownPlayer() : nullptr;
    if (self == nullptr || world_ == nullptr) {
        return std::nullopt;
    }
    const Zone* zone = world_->findZone(static_cast<MapZone>(self->zone), self->dungeonLevel);
    if (zone == nullptr) {
        return std::nullopt;
    }
    for (const Marker& marker: zone->markers) {
        if (marker.type != MarkerType::NPC || !marker.npc.has_value() ||
            std::abs(marker.x - static_cast<int32_t>(x)) > 1 ||
            std::abs(marker.y - static_cast<int32_t>(y)) > 1) {
            continue;
        }
        switch (*marker.npc) {
            case NpcType::PIERRE:
                return static_cast<uint8_t>(PointOfInterest::MARKET_PIERRE);
            case NpcType::CLINT:
                return static_cast<uint8_t>(PointOfInterest::MARKET_CLINT);
            case NpcType::MARNIE:
                return static_cast<uint8_t>(PointOfInterest::MARKET_MARNIE);
            case NpcType::ROBIN:
                return static_cast<uint8_t>(PointOfInterest::MARKET_ROBIN);
        }
    }
    return std::nullopt;
}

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
    if (!renderer_ || state_ == nullptr)
        return;
    try {
        SDL_PumpEvents();
        applyViewportSize();

        const SDL2pp::Point viewport(width(), height());
        if (viewport.x <= 0 || viewport.y <= 0)
            return;

        const auto frameNow = std::chrono::steady_clock::now();
        float frameDelta = 0.0F;
        if (hasLastFrameTime_) {
            frameDelta = std::chrono::duration<float>(frameNow - lastFrameTime_).count();
        }
        lastFrameTime_ = frameNow;
        hasLastFrameTime_ = true;
        // Un frame largo (alt-tab, resize) no debe adelantar la animación de golpe.
        frameDelta = std::clamp(frameDelta, 0.0F, 0.1F);

        const std::string& mapId = state_->current().mapId;
        if (!mapId.empty() && mapId != mapId_) {
            loadMap(mapId);
        }
        renderer_->SetDrawColor(SDL2pp::Color(24, 24, 24, 255));
        renderer_->Clear();

        const PlayerDTO* own = state_->ownPlayer();
        // Los sprites se anclan por los pies en el borde inferior de su celda (SpriteAnchor).
        // La cámara va media celda más abajo que la posición lógica para que ese borde quede en
        // el centro de la pantalla; mapa, sprites y hover comparten la misma cámara en X.
        const Zone* currentZone =
                (world_ && own) ?
                        world_->findZone(static_cast<MapZone>(own->zone), own->dungeonLevel) :
                        nullptr;
        if (own &&
            (!hasLastZone_ || lastZone_ != own->zone || lastDungeonLevel_ != own->dungeonLevel)) {
            zoneFade_ = 1.0F;
            lastZone_ = own->zone;
            lastDungeonLevel_ = own->dungeonLevel;
            hasLastZone_ = true;
        }

        // El DTO trae centi-celdas: la posición es continua y no hace falta interpolar. La
        // cámara sigue directo al jugador, así que no hay deslizamiento al soltar la tecla.
        if (own) {
            const float cameraX = PositionScale::toCells(own->x);
            const float cameraY = PositionScale::toCells(own->y);
            if (currentZone != nullptr) {
                camera_.clampTo(cameraX, cameraY + 0.5F, currentZone->width, currentZone->height,
                                viewport.x, viewport.y);
            } else {
                camera_.centerOn(cameraX, cameraY + 0.5F);
            }
        }

        // Recopilar drawables
        struct Drawable {
            int layer;  // 0 = suelo (trampas, cofres, items), 1 = actores
            float y;
            int kind;  // 0 jugador, 1 entidad, 2 item del suelo, 3 sprite (árbol)
            const void* ptr;
        };
        std::vector<Drawable> drawables;
        for (const auto& p: state_->current().players) {
            if (own && (p.zone != own->zone || p.dungeonLevel != own->dungeonLevel))
                continue;
            drawables.push_back({1, static_cast<float>(p.y), 0, &p});
        }
        for (const auto& e: state_->current().entities) {
            if (own && (e.zone != own->zone || e.dungeonLevel != own->dungeonLevel))
                continue;
            // Las trampas y los cofres se dibujan centrados en su celda: van en la capa del suelo
            // para que nunca tapen los pies de un jugador que pase por encima.
            const auto type = static_cast<EntityType>(e.entityType);
            const bool floorObject = type == EntityType::DUNGEON_TRAP ||
                                     type == EntityType::DUNGEON_CHEST || type == EntityType::SOIL;
            drawables.push_back({floorObject ? 0 : 1, static_cast<float>(e.y), 1, &e});
        }
        for (const auto& it: state_->current().items) {
            if (own && (it.zone != own->zone || it.dungeonLevel != own->dungeonLevel))
                continue;
            drawables.push_back({0, static_cast<float>(it.y), 2, &it});
        }
        // Un árbol se ordena por la fila del tronco: el jugador que pasa por detrás (más arriba)
        // queda tapado por las hojas, y el que pasa por delante se dibuja encima.
        const MapZone drawZone = own ? static_cast<MapZone>(own->zone) : MapZone::FARM;
        const uint8_t drawLevel = own ? own->dungeonLevel : 0;
        const std::vector<const PlacedSprite*> sortedSprites =
                mapRenderer_.sortedSprites(drawZone, drawLevel);
        std::transform(sortedSprites.begin(), sortedSprites.end(), std::back_inserter(drawables),
                       [](const PlacedSprite* sprite) {
                           return Drawable{1, static_cast<float>(sprite->y + sprite->height) - 0.5F,
                                           3, sprite};
                       });
        std::sort(drawables.begin(), drawables.end(), [](const Drawable& a, const Drawable& b) {
            if (a.layer != b.layer)
                return a.layer < b.layer;
            return a.y < b.y;
        });

        // Render
        mapRenderer_.render(*renderer_, viewport, camera_.x, camera_.y,
                            own ? static_cast<MapZone>(own->zone) : MapZone::FARM,
                            own ? own->dungeonLevel : 0);

        if (hoveredTile_.has_value()) {
            const int sx = camera_.toScreenX(hoveredTile_->first, viewport.x);
            const int sy = camera_.toScreenY(hoveredTile_->second, viewport.y);
            renderer_->SetDrawColor(SDL2pp::Color(255, 255, 255, 255));
            renderer_->DrawRect(SDL2pp::Rect(sx, sy, MapRenderer::CELL_PX, MapRenderer::CELL_PX));
        }

        // El inventario solo viaja en el snapshot del jugador local. Si se lo pasáramos a todos,
        // los demás jugadores aparecerían sosteniendo nuestro objeto.
        // Respetar el orden por Y: dibujar todos los jugadores y después todas las entidades
        // hacía que una trampa (o cualquier entidad) tapara al jugador aunque estuviera detrás.
        for (const auto& d: drawables) {
            if (d.kind == 0) {
                const auto* player = static_cast<const PlayerDTO*>(d.ptr);
                uint16_t playerHeldItemId = 0;
                if (own != nullptr && player->id == own->id) {
                    const ItemDTO* held = state_->itemInSlot(player->selectedSlot);
                    if (held != nullptr) {
                        playerHeldItemId = held->itemId;
                    }
                }
                playerRenderer_.render(*renderer_, camera_, viewport, {*player},
                                       own ? std::optional<uint16_t>{own->id} : std::nullopt,
                                       playerHeldItemId, frameDelta, localMoving_, localRunning_);
            } else if (d.kind == 1) {
                const auto* entity = static_cast<const EntityDTO*>(d.ptr);
                entityRenderer_.render(*renderer_, camera_, viewport, {*entity}, {});
            } else if (d.kind == 2) {
                const auto* item = static_cast<const GroundItemDTO*>(d.ptr);
                entityRenderer_.render(*renderer_, camera_, viewport, {}, {*item});
            } else if (d.kind == 3) {
                const auto* sprite = static_cast<const PlacedSprite*>(d.ptr);
                mapRenderer_.drawSprite(*renderer_, viewport, camera_.x, camera_.y, *sprite);
            }
        }

        if (alertTexture_ != nullptr && own != nullptr) {
            for (const Notification& alert: state_->alerts()) {
                if (alert.zone != static_cast<MapZone>(own->zone) ||
                    alert.dungeonLevel != own->dungeonLevel) {
                    continue;
                }
                const int x = camera_.toScreenX(alert.position.x, viewport.x);
                const int y = camera_.toScreenY(alert.position.y, viewport.y);
                renderer_->Copy(*alertTexture_, SDL2pp::NullOpt,
                                SDL2pp::Rect(x - 8, y - 24, 16, 16));
            }
        }

        if (own != nullptr) {
            SDL2pp::Texture* hud = hud_.get(state_->current().dayNumber, state_->current().hour,
                                            state_->current().minute, own->gold);
            if (hud != nullptr) {
                renderer_->Copy(*hud, SDL2pp::NullOpt,
                                SDL2pp::Rect(viewport.x - HudSprite::WIDTH, 4, HudSprite::WIDTH,
                                             HudSprite::HEIGHT));
            }

            // Barras separadas, apiladas y ancladas al borde inferior derecho de la pantalla.
            SDL2pp::Texture* bars = hud_.getBars(own->hp, own->maxHp, own->energy, own->maxEnergy);
            if (bars != nullptr) {
                renderer_->Copy(*bars, SDL2pp::NullOpt,
                                SDL2pp::Rect(viewport.x - HudSprite::BARS_WIDTH - 12,
                                             viewport.y - HudSprite::BARS_HEIGHT - 12,
                                             HudSprite::BARS_WIDTH, HudSprite::BARS_HEIGHT));
            }
        }

        if (zoneFade_ > 0.0F) {
            constexpr float FADE_SECONDS = 0.15F;
            renderer_->SetDrawBlendMode(SDL_BLENDMODE_BLEND);
            renderer_->SetDrawColor(0, 0, 0, static_cast<uint8_t>(zoneFade_ * 255.0F));
            renderer_->FillRect(SDL2pp::Rect(0, 0, viewport.x, viewport.y));
            renderer_->SetDrawBlendMode(SDL_BLENDMODE_NONE);
            zoneFade_ = std::max(0.0F, zoneFade_ - frameDelta / FADE_SECONDS);
        }

        renderer_->Present();
    } catch (const SDL2pp::Exception& e) {
        renderTimer_->stop();
        emit errorOccurred(QString("Render: %1").arg(QString::fromStdString(e.GetSDLError())));
    }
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
void GameView::bindState(const ClientState& state) { state_ = &state; }

void GameView::setLocalMovement(bool moving, bool running) {
    localMoving_ = moving;
    localRunning_ = running;
}

void GameView::reset() {
    mapId_.clear();
    world_.reset();
    hasLastFrameTime_ = false;
    zoneFade_ = 0.0F;
    hasLastZone_ = false;
    localMoving_ = false;
    localRunning_ = false;
    hoveredTile_.reset();
    mapRenderer_.setWorld(nullptr);
}


void GameView::shutdownSdl() {
    renderTimer_->stop();
    mapRenderer_.shutdown();
    playerRenderer_.shutdown();
    entityRenderer_.shutdown();
    alertTexture_.reset();
    hud_.shutdown();
    renderer_.reset();
    window_.reset();
    sdl_.reset();
}
GameView::~GameView() { shutdownSdl(); }
