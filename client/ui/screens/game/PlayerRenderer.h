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
                const std::vector<PlayerDTO>& players, const std::optional<uint16_t>& ownId,
                uint16_t heldItemId = 0, uint32_t tickId = 0, bool localMoving = false,
                bool localRunning = false);

    void shutdown();

private:
    struct AnimationState {
        uint16_t x{0};
        uint16_t y{0};
        uint32_t lastTick{0};
        float elapsed{0.0F};   // acumulador para el ciclo de 4 frames
        float idleTime{0.0F};  // tiempo desde el último cambio de posición
        float renderX{0.0F};
        float renderY{0.0F};
        bool initialized{false};
        int frame{0};
    };

    // Compone y cachea el sprite de un jugador.
    SDL2pp::Texture* spriteFor(const PlayerDTO& player, int frame, uint16_t heldItemId);
    SDL2pp::Texture* nameTexture(const PlayerDTO& player);
    int advanceFrame(const PlayerDTO& player, uint32_t tickId, bool moving, bool running);

    SDL2pp::Renderer* renderer_ = nullptr;
    CharacterRenderer characterRenderer_;
    TextureCache cache_;
    TextureCache nameCache_;
    std::unordered_map<uint16_t, AnimationState> animations_;
};

#endif
