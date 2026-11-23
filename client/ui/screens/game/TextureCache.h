#ifndef TEXTURE_CACHE_H
#define TEXTURE_CACHE_H

#include <QImage>
#include <functional>
#include <memory>
#include <unordered_map>

#include "SDL2pp/SDL2pp.hh"

// Sube una imagen de Qt a la GPU como textura con transparencia. nullptr si la imagen está vacía.
std::unique_ptr<SDL2pp::Texture> textureFromImage(SDL2pp::Renderer& renderer, const QImage& image);

class TextureCache {
public:
    SDL2pp::Texture* get(uint64_t key, std::function<std::unique_ptr<SDL2pp::Texture>()> factory);

    // Libera todas las texturas.
    void clear();

private:
    std::unordered_map<uint64_t, std::unique_ptr<SDL2pp::Texture>> cache_;
};

#endif
