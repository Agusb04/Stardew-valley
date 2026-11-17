#include "TextureCache.h"

#include <utility>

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
