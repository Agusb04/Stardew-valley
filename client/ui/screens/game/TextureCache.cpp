#include "TextureCache.h"

#include <memory>
#include <utility>

std::unique_ptr<SDL2pp::Texture> textureFromImage(SDL2pp::Renderer& renderer, const QImage& image) {
    if (image.isNull())
        return nullptr;
    const QImage rgba = image.convertToFormat(QImage::Format_RGBA8888);
    SDL2pp::Surface surface(const_cast<uchar*>(rgba.constBits()), rgba.width(), rgba.height(), 32,
                            rgba.bytesPerLine(), 0x000000ffu, 0x0000ff00u, 0x00ff0000u,
                            0xff000000u);
    auto texture = std::make_unique<SDL2pp::Texture>(renderer, surface);
    texture->SetBlendMode(SDL_BLENDMODE_BLEND);
    return texture;
}

SDL2pp::Texture* TextureCache::get(uint64_t key,
                                   std::function<std::unique_ptr<SDL2pp::Texture>()> factory) {
    auto it = cache_.find(key);
    if (it != cache_.end()) {
        return it->second.get();
    }

    auto texture = factory();
    if (!texture)
        return nullptr;

    return cache_.emplace(key, std::move(texture)).first->second.get();
}

void TextureCache::clear() { cache_.clear(); }
