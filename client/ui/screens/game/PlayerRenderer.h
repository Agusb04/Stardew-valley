#ifndef PLAYER_RENDERER_H
#define PLAYER_RENDERER_H

#include <algorithm>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <unordered_map>
#include <vector>

#include "Camera.h"
#include "SDL2pp/SDL2pp.hh"
#include "TextureCache.h"
#include "character/CharacterRenderer.h"
#include "common/snapshots/PlayerDTO.h"
#include "common/snapshots/Snapshot.h"

class PlayerRenderer {
public:
    bool load(SDL2pp::Renderer& renderer);


    void render(SDL2pp::Renderer& renderer, const Camera& camera, const SDL2pp::Point& viewport,
                const std::vector<PlayerDTO>& players, const std::optional<uint16_t>& ownId);

    void shutdown();

private:
    // Compone y cachea el sprite de un jugador.
    SDL2pp::Texture* spriteFor(const PlayerDTO& player);

    SDL2pp::Renderer* renderer_ = nullptr;
    CharacterRenderer characterRenderer_;
    TextureCache cache_;
};

#endif
