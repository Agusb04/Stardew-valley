#ifndef TEXTURE_CACHE_H
#define TEXTURE_CACHE_H


#include <SDL2pp/SDL2pp.hh>  // NOLINT(build/include_order)
#include <functional>
#include <memory>
#include <unordered_map>

class TextureCache {
public:
    SDL2pp::Texture* get(uint64_t key, std::function<std::unique_ptr<SDL2pp::Texture>()> factory);

    // Libera todas las texturas.
    void clear();

private:
    std::unordered_map<uint64_t, std::unique_ptr<SDL2pp::Texture>> cache_;
};

#endif
