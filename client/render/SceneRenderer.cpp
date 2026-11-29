#include "render/SceneRenderer.h"

#include <QCoreApplication>
#include <QDir>
#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "common/map/MapSerializer.h"
#include "common/map/ZoneCatalog.h"
#include "common/snapshots/PositionScale.h"

namespace {

QString findAssetsDir() {
    const QString besideBinary = QCoreApplication::applicationDirPath() + "/assets";
    if (QFileInfo(besideBinary).isDir()) {
        return besideBinary;
    }
    return QDir::currentPath() + "/assets";
}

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

std::optional<QString> SceneRenderer::initialize(SDL2pp::Renderer& renderer) {
    QStringList errors;
    if (!mapRenderer_.load(renderer, findAssetsDir())) {
        errors << "No se pudieron cargar los tiles del mapa (carpeta assets)";
    }
    mapRenderer_.setWorld(world_);
    if (!playerRenderer_.load(renderer)) {
        errors << "No se pudo inicializar PlayerRenderer";
    }
    if (!entityRenderer_.load(renderer)) {
        errors << "No se pudo inicializar EntityRenderer";
    }
    hud_.load(renderer);
    if (!errors.isEmpty()) {
        return errors.join("; ");
    }
    return std::nullopt;
}

void SceneRenderer::shutdown() {
    mapRenderer_.shutdown();
    playerRenderer_.shutdown();
    entityRenderer_.shutdown();
    hud_.shutdown();
}

std::optional<QString> SceneRenderer::loadMap(const std::string& mapId) {
    // Se recuerda el id aunque falle, así no se reintenta (ni se repite el error) en cada snapshot.
    mapId_ = mapId;
    const QString path = findMapFile(mapId);
    if (path.isEmpty()) {
        return QString("No se encontró el mapa '%1' (maps/%1.toml)")
                .arg(QString::fromStdString(mapId));
    }
    try {
        world_ = std::make_shared<const WorldMap>(MapSerializer::load(path.toStdString()));
        mapRenderer_.setWorld(world_);
    } catch (const std::exception& error) {
        return QString("No se pudo cargar el mapa '%1': %2")
                .arg(QString::fromStdString(mapId), error.what());
    }
    return std::nullopt;
}

void SceneRenderer::reset() {
    mapId_.clear();
    world_.reset();
    zoneFade_ = 0.0F;
    hasLastZone_ = false;
    blood_.clear();
    // Cada partida empieza con animaciones limpias, pero sin recargar las texturas.
    entityRenderer_.reset();
    playerRenderer_.reset();
    mapRenderer_.setWorld(nullptr);
}

namespace {

// Filtro oscuro de la noche sobre las zonas exteriores. El día va de las 6:00 a las 2:00: desde las
// 18:00 anochece de a poco, de 20:00 a 24:00 es noche cerrada y de 24:00 a 6:00 sigue oscuro.
constexpr uint8_t NIGHT_MAX_ALPHA = 110;
constexpr int DUSK_START_HOUR = 18;
constexpr int NIGHT_START_HOUR = 20;
constexpr int DAWN_HOUR = 6;

uint8_t nightAlpha(uint8_t hour, uint8_t minute) {
    if (hour < DAWN_HOUR || hour >= NIGHT_START_HOUR) {
        return NIGHT_MAX_ALPHA;
    }
    if (hour < DUSK_START_HOUR) {
        return 0;
    }
    const float progress =
            (static_cast<float>(hour - DUSK_START_HOUR) + static_cast<float>(minute) / 60.0F) /
            static_cast<float>(NIGHT_START_HOUR - DUSK_START_HOUR);
    return static_cast<uint8_t>(progress * NIGHT_MAX_ALPHA);
}

bool isOutdoorZone(uint8_t zone) {
    const ZoneInfo* info = findZoneInfo(static_cast<MapZone>(zone));
    return info != nullptr && info->kind == ZoneKind::OUTDOOR;
}

}  // namespace

void SceneRenderer::updateZoneFade(const PlayerDTO* own) {
    if (own != nullptr &&
        (!hasLastZone_ || lastZone_ != own->zone || lastDungeonLevel_ != own->dungeonLevel)) {
        zoneFade_ = 1.0F;
        lastZone_ = own->zone;
        lastDungeonLevel_ = own->dungeonLevel;
        hasLastZone_ = true;
    }
}

void SceneRenderer::updateCamera(const PlayerDTO* own, const Zone* currentZone,
                                 const SDL2pp::Point& viewport) {
    if (own == nullptr) {
        return;
    }
    // El DTO trae centi-celdas: la posición es continua y no hace falta interpolar. La cámara sigue
    // directo al jugador, así que no hay deslizamiento al soltar la tecla. Los sprites se anclan
    // por los pies en el borde inferior de su celda (SpriteAnchor): la cámara va media celda más
    // abajo que la posición lógica para que ese borde quede en el centro de la pantalla.
    const float cameraX = PositionScale::toCells(own->x);
    const float cameraY = PositionScale::toCells(own->y);
    if (currentZone != nullptr) {
        camera_.clampTo(cameraX, cameraY + 0.5F, currentZone->width, currentZone->height,
                        viewport.x, viewport.y);
    } else {
        camera_.centerOn(cameraX, cameraY + 0.5F);
    }
}

std::vector<SceneRenderer::Drawable> SceneRenderer::collectDrawables(const ClientState& state,
                                                                     const PlayerDTO* own,
                                                                     MapZone drawZone,
                                                                     uint8_t drawLevel) const {
    // Jugadores, entidades e ítems viajan en centi-celdas y los sprites del mapa están en celdas:
    // se ordenan todos en celdas, si no el jugador siempre quedaría delante de los árboles.
    std::vector<Drawable> drawables;
    for (const auto& p: state.current().players) {
        if (own != nullptr && (p.zone != own->zone || p.dungeonLevel != own->dungeonLevel)) {
            continue;
        }
        drawables.push_back({1, PositionScale::toCells(p.y), DrawableKind::PLAYER, &p});
    }
    for (const auto& e: state.current().entities) {
        if (own != nullptr && (e.zone != own->zone || e.dungeonLevel != own->dungeonLevel)) {
            continue;
        }
        // Las trampas y los cofres se dibujan centrados en su celda: van en la capa del suelo para
        // que nunca tapen los pies de un jugador que pase por encima.
        const auto type = static_cast<EntityType>(e.entityType);
        const bool floorObject = type == EntityType::DUNGEON_TRAP ||
                                 type == EntityType::DUNGEON_CHEST || type == EntityType::SOIL;
        drawables.push_back(
                {floorObject ? 0 : 1, PositionScale::toCells(e.y), DrawableKind::ENTITY, &e});
    }
    for (const auto& it: state.current().items) {
        if (own != nullptr && (it.zone != own->zone || it.dungeonLevel != own->dungeonLevel)) {
            continue;
        }
        drawables.push_back({0, PositionScale::toCells(it.y), DrawableKind::GROUND_ITEM, &it});
    }
    // Un árbol se ordena por la fila del tronco: el jugador que pasa por detrás (más arriba) queda
    // tapado por las hojas, y el que pasa por delante se dibuja encima.
    const std::vector<const PlacedSprite*> sortedSprites =
            mapRenderer_.sortedSprites(drawZone, drawLevel);
    std::transform(sortedSprites.begin(), sortedSprites.end(), std::back_inserter(drawables),
                   [](const PlacedSprite* sprite) {
                       return Drawable{1, static_cast<float>(sprite->y + sprite->height) - 0.5F,
                                       DrawableKind::SPRITE, sprite};
                   });
    std::sort(drawables.begin(), drawables.end(), [](const Drawable& a, const Drawable& b) {
        if (a.layer != b.layer) {
            return a.layer < b.layer;
        }
        return a.y < b.y;
    });
    return drawables;
}

void SceneRenderer::addBlood(float x, float y, uint8_t zone, uint8_t level) {
    blood_.push_back({x, y, zone, level, 6.0F});
}

void SceneRenderer::drawBlood(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport,
                              MapZone zone, uint8_t level, float frameDelta) {
    const uint8_t zoneByte = static_cast<uint8_t>(zone);
    for (auto it = blood_.begin(); it != blood_.end();) {
        it->remaining -= frameDelta;
        if (it->remaining <= 0.0F || it->zone != zoneByte || it->level != level) {
            it = blood_.erase(it);
            continue;
        }
        const int sx = camera_.toScreenX(it->x, viewport.x);
        const int sy = camera_.toScreenY(it->y, viewport.y) + MapRenderer::CELL_PX / 2;
        const int cell = MapRenderer::CELL_PX;
        renderer.SetDrawColor(SDL2pp::Color(96, 12, 12, 255));
        renderer.FillRect(SDL2pp::Rect(sx - cell / 3, sy - cell / 8, cell * 2 / 3, cell / 4));
        renderer.SetDrawColor(SDL2pp::Color(135, 22, 22, 255));
        renderer.FillRect(SDL2pp::Rect(sx - cell / 6, sy - cell / 12, cell / 3, cell / 6));
        ++it;
    }
}

void SceneRenderer::drawHoveredTile(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport,
                                    const std::pair<uint16_t, uint16_t>& hoveredTile) {
    const int sx = camera_.toScreenX(hoveredTile.first, viewport.x);
    const int sy = camera_.toScreenY(hoveredTile.second, viewport.y);
    renderer.SetDrawColor(SDL2pp::Color(255, 255, 255, 255));
    renderer.DrawRect(SDL2pp::Rect(sx, sy, MapRenderer::CELL_PX, MapRenderer::CELL_PX));
}

void SceneRenderer::drawDrawables(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport,
                                  const ClientState& state, const PlayerDTO* own,
                                  const std::vector<Drawable>& drawables, bool localMoving,
                                  bool localRunning, float frameDelta) {
    // Respetar el orden por Y: dibujar todos los jugadores y después todas las entidades hacía que
    // una trampa (o cualquier entidad) tapara al jugador aunque estuviera detrás.
    for (const auto& d: drawables) {
        switch (d.kind) {
            case DrawableKind::PLAYER: {
                const auto* player = static_cast<const PlayerDTO*>(d.ptr);
                // El inventario solo viaja en el snapshot del jugador local. Si se lo pasáramos a
                // todos, los demás jugadores aparecerían sosteniendo nuestro objeto.
                uint16_t playerHeldItemId = 0;
                if (own != nullptr && player->id == own->id) {
                    const ItemDTO* held = state.itemInSlot(player->selectedSlot);
                    if (held != nullptr) {
                        playerHeldItemId = held->itemId;
                    }
                }
                playerRenderer_.render(
                        renderer, camera_, viewport, {*player},
                        own != nullptr ? std::optional<uint16_t>{own->id} : std::nullopt,
                        playerHeldItemId, frameDelta, localMoving, localRunning);
                break;
            }
            case DrawableKind::ENTITY:
                entityRenderer_.render(renderer, camera_, viewport,
                                       {*static_cast<const EntityDTO*>(d.ptr)}, {});
                break;
            case DrawableKind::GROUND_ITEM:
                entityRenderer_.render(renderer, camera_, viewport, {},
                                       {*static_cast<const GroundItemDTO*>(d.ptr)});
                break;
            case DrawableKind::SPRITE:
                mapRenderer_.drawSprite(renderer, viewport, camera_.x, camera_.y,
                                        *static_cast<const PlacedSprite*>(d.ptr));
                break;
        }
    }
}

void SceneRenderer::drawAlerts(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport,
                               const ClientState& state, const PlayerDTO& own,
                               SDL2pp::Texture& alertTexture) {
    for (const Notification& alert: state.alerts()) {
        if (alert.zone != static_cast<MapZone>(own.zone) ||
            alert.dungeonLevel != own.dungeonLevel) {
            continue;
        }
        const int x = camera_.toScreenX(alert.position.x, viewport.x);
        const int y = camera_.toScreenY(alert.position.y, viewport.y);
        renderer.Copy(alertTexture, SDL2pp::NullOpt, SDL2pp::Rect(x - 8, y - 24, 16, 16));
    }
}

void SceneRenderer::drawNightOverlay(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport,
                                     const ClientState& state) {
    // De noche, las zonas exteriores se oscurecen. Va antes del HUD para que no se oscurezca.
    const uint8_t alpha = nightAlpha(state.current().hour, state.current().minute);
    if (alpha == 0) {
        return;
    }
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(10, 15, 50, alpha);
    renderer.FillRect(SDL2pp::Rect(0, 0, viewport.x, viewport.y));
    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
}

void SceneRenderer::drawHud(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport,
                            const ClientState& state, const PlayerDTO& own) {
    SDL2pp::Texture* hud = hud_.get(state.current().dayNumber, state.current().hour,
                                    state.current().minute, own.gold);
    if (hud != nullptr) {
        renderer.Copy(*hud, SDL2pp::NullOpt,
                      SDL2pp::Rect(viewport.x - HudSprite::WIDTH, 4, HudSprite::WIDTH,
                                   HudSprite::HEIGHT));
    }

    // Barras separadas, apiladas y ancladas al borde inferior derecho de la pantalla.
    SDL2pp::Texture* bars = hud_.getBars(own.hp, own.maxHp, own.energy, own.maxEnergy);
    if (bars != nullptr) {
        renderer.Copy(*bars, SDL2pp::NullOpt,
                      SDL2pp::Rect(viewport.x - HudSprite::BARS_WIDTH - 12,
                                   viewport.y - HudSprite::BARS_HEIGHT - 12, HudSprite::BARS_WIDTH,
                                   HudSprite::BARS_HEIGHT));
    }
}

void SceneRenderer::drawZoneFade(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport,
                                 float frameDelta) {
    if (zoneFade_ <= 0.0F) {
        return;
    }
    constexpr float FADE_SECONDS = 0.15F;
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(0, 0, 0, static_cast<uint8_t>(zoneFade_ * 255.0F));
    renderer.FillRect(SDL2pp::Rect(0, 0, viewport.x, viewport.y));
    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
    zoneFade_ = std::max(0.0F, zoneFade_ - frameDelta / FADE_SECONDS);
}

RenderOutcome SceneRenderer::render(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport,
                                    const ClientState& state,
                                    const std::optional<std::pair<uint16_t, uint16_t>>& hoveredTile,
                                    bool localMoving, bool localRunning, float frameDelta,
                                    SDL2pp::Texture* alertTexture) {
    std::optional<QString> error;
    try {
        const std::string& mapId = state.current().mapId;
        if (!mapId.empty() && mapId != mapId_) {
            error = loadMap(mapId);
        }
        renderer.SetDrawColor(SDL2pp::Color(24, 24, 24, 255));
        renderer.Clear();

        const PlayerDTO* own = state.ownPlayer();
        const Zone* currentZone =
                (world_ && own) ?
                        world_->findZone(static_cast<MapZone>(own->zone), own->dungeonLevel) :
                        nullptr;
        updateZoneFade(own);
        updateCamera(own, currentZone, viewport);

        const MapZone drawZone = own != nullptr ? static_cast<MapZone>(own->zone) : MapZone::FARM;
        const uint8_t drawLevel = own != nullptr ? own->dungeonLevel : 0;
        const std::vector<Drawable> drawables = collectDrawables(state, own, drawZone, drawLevel);

        mapRenderer_.render(renderer, viewport, camera_.x, camera_.y, drawZone, drawLevel);
        drawBlood(renderer, viewport, drawZone, drawLevel, frameDelta);
        if (hoveredTile.has_value()) {
            drawHoveredTile(renderer, viewport, *hoveredTile);
        }
        drawDrawables(renderer, viewport, state, own, drawables, localMoving, localRunning,
                      frameDelta);

        if (own != nullptr) {
            if (alertTexture != nullptr) {
                drawAlerts(renderer, viewport, state, *own, *alertTexture);
            }
            if (isOutdoorZone(own->zone)) {
                drawNightOverlay(renderer, viewport, state);
            }
            drawHud(renderer, viewport, state, *own);
        }
        drawZoneFade(renderer, viewport, frameDelta);

        renderer.Present();
    } catch (const SDL2pp::Exception& e) {
        return {QString("Render: %1").arg(QString::fromStdString(e.GetSDLError())), true};
    }
    return {error, false};
}
