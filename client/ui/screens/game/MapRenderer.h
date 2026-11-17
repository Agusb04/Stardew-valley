#ifndef MAP_RENDERER_H
#define MAP_RENDERER_H


#include <SDL2pp/SDL2pp.hh>  // NOLINT(build/include_order)
#include <memory>
#include <string>

class MapRenderer {
public:
    // Carga el tileset y prepara el renderer. Devuelve false si falla.
    bool load(SDL2pp::Renderer& renderer, const std::string& tilesetPath);

    // Dibuja los tiles visibles alrededor de la cámara.
    void render(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport, float cameraX,
                float cameraY);

    void shutdown();

private:
    std::unique_ptr<SDL2pp::Texture> tileset;

    // Mapea tile ID → región del tileset PNG (x, y, w, h)
    struct TileRegion {
        int x, y, w, h;
    };
    static TileRegion getTileRegion(int tileId);
};

#endif
