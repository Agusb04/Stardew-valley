#include "MapRenderer.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "common/map/SpriteCatalog.h"

namespace {

constexpr const char* OBJECT_TILESET_FILE = "Farm/Environment/objects_01_16x16.png";
constexpr int TILE_SCALE = MapRenderer::CELL_PX / Tileset::TILE_SIZE;

}  // namespace

bool MapRenderer::load(SDL2pp::Renderer& renderer, const QString& assetsDir) {
    renderer_ = &renderer;
    groundTiles_ = std::make_unique<TileAtlas>(assetsDir);
    objectTiles_ = std::make_unique<Tileset>(assetsDir + "/" + OBJECT_TILESET_FILE);
    spriteImages_ = std::make_unique<SpriteImages>(assetsDir);
    return groundTiles_->isLoaded();
}

void MapRenderer::setWorld(std::shared_ptr<const WorldMap> world) { world_ = std::move(world); }

SDL2pp::Texture* MapRenderer::tileTexture(Layer layer, uint16_t tile) {
    const uint64_t key = (static_cast<uint64_t>(layer) << 32) | tile;
    return tileCache_.get(key, [&]() -> std::unique_ptr<SDL2pp::Texture> {
        QPixmap pixmap;
        if (layer == GROUND && groundTiles_) {
            pixmap = groundTiles_->tile(tile);
        } else if (layer == OBJECT && objectTiles_ && objectTiles_->isLoaded()) {
            pixmap = objectTiles_->tile(tile);
        }
        return textureFromImage(*renderer_, pixmap.toImage());
    });
}

SDL2pp::Texture* MapRenderer::spriteTexture(const std::string& spriteId) {
    const auto it = spriteCache_.find(spriteId);
    if (it != spriteCache_.end()) {
        return it->second.get();
    }
    std::unique_ptr<SDL2pp::Texture> texture;
    const SpriteDefinition* definition = findSprite(spriteId);
    if (definition != nullptr && spriteImages_) {
        texture = textureFromImage(*renderer_, spriteImages_->pixmap(*definition).toImage());
    }
    return spriteCache_.emplace(spriteId, std::move(texture)).first->second.get();
}

void MapRenderer::render(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport, float cameraX,
                         float cameraY, MapZone zone, uint8_t level) {
    const Zone* current = world_ ? world_->findZone(zone, level) : nullptr;
    if (current == nullptr || renderer_ == nullptr) {
        renderer.SetDrawColor(SDL2pp::Color(60, 90, 50, 255));
        renderer.Clear();
        return;
    }

    // Fondo ambiental acorde a la zona para lo que queda fuera de la misma.
    SDL2pp::Color ambientColor(24, 24, 24, 255);
    switch (zone) {
        case MapZone::FARM:
        case MapZone::COMMUNITY_CENTER_LAND:
        case MapZone::MARNIE_LAND:
        case MapZone::PIERRE_LAND:
        case MapZone::ROBIN_LAND:
        case MapZone::CLINT_LAND:
        case MapZone::DUNGEON_LAND:
            ambientColor = SDL2pp::Color(74, 138, 56, 255);  // Verde pasto natural
            break;
        case MapZone::CABIN:
        case MapZone::PIERRE_SHOP:
        case MapZone::ROBIN_SHOP:
        case MapZone::CLINT_SHOP:
        case MapZone::MARNIE_SHOP:
        case MapZone::COMMUNITY_CENTER:
            ambientColor = SDL2pp::Color(44, 30, 22, 255);  // Madera oscura interior
            break;
        case MapZone::DUNGEON:
            ambientColor = SDL2pp::Color(22, 18, 26, 255);  // Roca de mazmorra
            break;
        default:
            ambientColor = SDL2pp::Color(32, 32, 32, 255);
            break;
    }
    renderer.SetDrawColor(ambientColor);
    renderer.Clear();

    // La celda (cx, cy) se dibuja con su esquina de arriba a la izquierda en
    // (cx - cameraX) * CELL_PX + viewport / 2, igual que Camera::toScreenX.
    const float halfW = static_cast<float>(viewport.x) / 2.0f / CELL_PX;
    const float halfH = static_cast<float>(viewport.y) / 2.0f / CELL_PX;
    const int firstX = std::max(0, static_cast<int>(std::floor(cameraX - halfW)));
    const int firstY = std::max(0, static_cast<int>(std::floor(cameraY - halfH)));
    const int lastX = std::min(static_cast<int>(current->width) - 1,
                               static_cast<int>(std::ceil(cameraX + halfW)));
    const int lastY = std::min(static_cast<int>(current->height) - 1,
                               static_cast<int>(std::ceil(cameraY + halfH)));

    // Un único origen para toda la grilla. Calcular la esquina de cada celda con floor por
    // separado puede dejar dos celdas vecinas a 49 px en vez de 48, y el píxel que sobra muestra
    // el color de fondo. Derivar todas las esquinas del mismo origen garantiza el espaciado exacto.
    const int originX = static_cast<int>(std::floor(-cameraX * CELL_PX)) + viewport.x / 2;
    const int originY = static_cast<int>(std::floor(-cameraY * CELL_PX)) + viewport.y / 2;
    const auto screenX = [originX](int cell) { return originX + cell * CELL_PX; };
    const auto screenY = [originY](int cell) { return originY + cell * CELL_PX; };

    for (int y = firstY; y <= lastY; ++y) {
        for (int x = firstX; x <= lastX; ++x) {
            const size_t index = current->index(x, y);
            // Un píxel de solape cubre cualquier rendija subpíxel en el borde de la celda.
            const SDL2pp::Rect dst(screenX(x), screenY(y), CELL_PX + 1, CELL_PX + 1);

            const uint16_t ground = current->ground.cells[index];
            if (ground != 0) {
                if (SDL2pp::Texture* texture = tileTexture(GROUND, ground)) {
                    renderer.Copy(*texture, SDL2pp::NullOpt, dst);
                } else {
                    renderer.SetDrawColor(SDL2pp::Color(96, 160, 72, 255));
                    renderer.FillRect(dst);
                }
            }

            const uint16_t object = current->objects.cells[index];
            if (object != 0) {
                if (SDL2pp::Texture* texture = tileTexture(OBJECT, object)) {
                    renderer.Copy(*texture, SDL2pp::NullOpt, dst);
                } else {
                    renderer.SetDrawColor(SDL2pp::Color(60, 40, 20, 255));
                    renderer.FillRect(SDL2pp::Rect(dst.x + CELL_PX / 4, dst.y + CELL_PX / 4,
                                                   CELL_PX / 2, CELL_PX / 2));
                }
            }
        }
    }

    // Sprites: a su tamaño real agrandado, pegados a la esquina de abajo a la izquierda de su
    // huella. Los que se pueden rodear (árboles) los dibuja GameView junto a los jugadores, para
    // ordenarlos por altura y que el jugador quede detrás de las hojas.
    for (const PlacedSprite& sprite: current->sprites) {
        if (!isSortedSprite(sprite)) {
            drawSprite(renderer, viewport, cameraX, cameraY, sprite);
        }
    }
}

bool MapRenderer::isSortedSprite(const PlacedSprite& sprite) {
    const SpriteDefinition* definition = findSprite(sprite.sprite);
    return definition != nullptr && definition->blockedRows > 0;
}

std::vector<const PlacedSprite*> MapRenderer::sortedSprites(MapZone zone, uint8_t level) const {
    std::vector<const PlacedSprite*> result;
    const Zone* current = world_ ? world_->findZone(zone, level) : nullptr;
    if (current == nullptr) {
        return result;
    }
    for (const PlacedSprite& sprite: current->sprites) {
        if (isSortedSprite(sprite)) {
            result.push_back(&sprite);
        }
    }
    return result;
}

void MapRenderer::drawSprite(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport,
                             float cameraX, float cameraY, const PlacedSprite& sprite) {
    const int left =
            static_cast<int>(std::floor((static_cast<float>(sprite.x) - cameraX) * CELL_PX)) +
            viewport.x / 2;
    const int bottom =
            static_cast<int>(std::floor((static_cast<float>(sprite.y + sprite.height) - cameraY) *
                                        CELL_PX)) +
            viewport.y / 2;
    const int footprintW = sprite.width * CELL_PX;
    const int footprintH = sprite.height * CELL_PX;
    SDL2pp::Texture* texture = spriteTexture(sprite.sprite);
    if (texture == nullptr) {
        if (left < viewport.x && left + footprintW > 0 && bottom - footprintH < viewport.y &&
            bottom > 0) {
            renderer.SetDrawColor(SDL2pp::Color(160, 60, 160, 160));
            renderer.FillRect(SDL2pp::Rect(left, bottom - footprintH, footprintW, footprintH));
        }
        return;
    }
    const int width = texture->GetWidth() * TILE_SCALE;
    const int height = texture->GetHeight() * TILE_SCALE;
    const int top = bottom - height;
    if (left >= viewport.x || left + width <= 0 || top >= viewport.y || bottom <= 0) {
        return;
    }
    renderer.Copy(*texture, SDL2pp::NullOpt, SDL2pp::Rect(left, top, width, height));
}

void MapRenderer::shutdown() {
    tileCache_.clear();
    spriteCache_.clear();
    groundTiles_.reset();
    objectTiles_.reset();
    spriteImages_.reset();
    world_.reset();
    renderer_ = nullptr;
}
