#ifndef MAP_RENDERER_H
#define MAP_RENDERER_H

#include <QString>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "SDL2pp/SDL2pp.hh"
#include "TextureCache.h"
#include "common/constants/model/MapZone.h"
#include "common/map/MapData.h"
#include "editor/view/SpriteImages.h"
#include "editor/view/TileAtlas.h"
#include "editor/view/Tileset.h"

// Dibuja una zona de un WorldMap (el mundo hecho con el editor): suelo, objetos de tiles y sprites.
// Cada celda mide CELL_PX píxeles en pantalla; los tiles y sprites del editor son de 16 px, así que
// se agrandan al doble.
class MapRenderer {
public:
    static constexpr int CELL_PX = 48;

    // Prepara los cargadores de imágenes (carpeta assets). Devuelve false si no hay tiles de suelo.
    bool load(SDL2pp::Renderer& renderer, const QString& assetsDir);

    void setWorld(std::shared_ptr<const WorldMap> world);

    // Dibuja la zona `zone` (nivel `level`) alrededor de la cámara (en celdas). Si falta el mapa o
    // la zona dibuja un fondo liso, así la vista sigue siendo usable.
    void render(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport, float cameraX,
                float cameraY, MapZone zone, uint8_t level);

    // Los sprites que se dibujan junto a los jugadores y no con el suelo (los árboles).
    std::vector<const PlacedSprite*> sortedSprites(MapZone zone, uint8_t level) const;
    void drawSprite(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport, float cameraX,
                    float cameraY, const PlacedSprite& sprite);

    void shutdown();

private:
    static bool isSortedSprite(const PlacedSprite& sprite);

    enum Layer : uint64_t { GROUND = 0, OBJECT = 1 };

    SDL2pp::Texture* tileTexture(Layer layer, uint16_t tile);
    SDL2pp::Texture* spriteTexture(const std::string& spriteId);

    SDL2pp::Renderer* renderer_ = nullptr;
    std::shared_ptr<const WorldMap> world_;
    std::unique_ptr<TileAtlas> groundTiles_;
    std::unique_ptr<Tileset> objectTiles_;
    std::unique_ptr<SpriteImages> spriteImages_;
    TextureCache tileCache_;
    // Un sprite que no se pudo cargar queda con nullptr para no reintentar cada cuadro.
    std::unordered_map<std::string, std::unique_ptr<SDL2pp::Texture>> spriteCache_;
};

#endif  // MAP_RENDERER_H
