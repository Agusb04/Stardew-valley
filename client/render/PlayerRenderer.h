#ifndef PLAYER_RENDERER_H
#define PLAYER_RENDERER_H

#include <algorithm>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <unordered_map>
#include <vector>

#include "SDL2pp/SDL2pp.hh"
#include "TextureCache.h"
#include "common/snapshots/PlayerDTO.h"
#include "common/snapshots/Snapshot.h"
#include "render/Camera.h"
#include "render/character/CharacterRenderer.h"

class PlayerRenderer {
public:
    bool load(SDL2pp::Renderer& renderer);


    void render(SDL2pp::Renderer& renderer, const Camera& camera, const SDL2pp::Point& viewport,
                const std::vector<PlayerDTO>& players, const std::optional<uint16_t>& ownId,
                uint16_t heldItemId, float frameDelta, bool localMoving, bool localRunning);

    // Descarta animaciones y temporizadores entre partidas; conserva las texturas en caché.
    void reset();
    void shutdown();

private:
    struct AnimationState {
        uint16_t x{0};
        uint16_t y{0};
        float elapsed{0.0F};   // acumulador para el ciclo de 4 frames
        float idleTime{0.0F};  // tiempo desde el último cambio de posición
        int frame{0};
    };

    // Compone y cachea el sprite de un jugador.
    SDL2pp::Texture* spriteFor(const PlayerDTO& player, int frame, uint16_t heldItemId,
                               int actionFrame, uint8_t actionState);
    SDL2pp::Texture* nameTexture(const PlayerDTO& player);
    int advanceFrame(const PlayerDTO& player, float frameDelta, bool moving, bool running);
    int actionFrameFor(uint16_t playerId, uint8_t state, float frameDelta);

    SDL2pp::Renderer* renderer_ = nullptr;
    CharacterRenderer characterRenderer_;
    TextureCache cache_;
    TextureCache nameCache_;
    std::unordered_map<uint16_t, AnimationState> animations_;
    std::unordered_map<uint16_t, float> actionTimers_;
};

#endif
