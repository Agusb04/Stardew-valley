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

class MapRenderer {
public:
    static constexpr int CELL_PX = 48;

    bool load(SDL2pp::Renderer& renderer, const QString& assetsDir);

    void setWorld(std::shared_ptr<const WorldMap> world);

    void render(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport, float cameraX,
                float cameraY, MapZone zone, uint8_t level);

    std::vector<const PlacedSprite*> sortedSprites(MapZone zone, uint8_t level) const;
    void drawSprite(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport, float cameraX,
                    float cameraY, const PlacedSprite& sprite);

    void shutdown();

private:
    static bool isSortedSprite(const PlacedSprite& sprite);


    SDL2pp::Texture* tileTexture(uint16_t tile);
    SDL2pp::Texture* spriteTexture(const std::string& spriteId);

    SDL2pp::Renderer* renderer_ = nullptr;
    std::shared_ptr<const WorldMap> world_;
    std::unique_ptr<TileAtlas> groundTiles_;
    std::unique_ptr<SpriteImages> spriteImages_;
    TextureCache tileCache_;
    std::unordered_map<std::string, std::unique_ptr<SDL2pp::Texture>> spriteCache_;
};

#endif  // MAP_RENDERER_H
