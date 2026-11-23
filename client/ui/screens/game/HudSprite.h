#ifndef HUD_SPRITE_H
#define HUD_SPRITE_H

#include <QImage>
#include <cstdint>
#include <memory>

#include "SDL2pp/SDL2pp.hh"

// Compone el HUD del reloj sobre una QImage y lo sube a SDL. Se actualiza solo cuando
// cambian día/hora/minuto/oro, para que no parpadee con los snapshots.
class HudSprite {
public:
    static constexpr int WIDTH = 284;
    static constexpr int HEIGHT = 236;

    void load(SDL2pp::Renderer& renderer);
    SDL2pp::Texture* get(uint16_t day, uint8_t hour, uint8_t minute, uint32_t gold);
    void shutdown();

private:
    SDL2pp::Renderer* renderer_ = nullptr;
    uint64_t key_ = 0;
    std::unique_ptr<SDL2pp::Texture> texture_;
};

QImage renderHudImage(uint16_t day, uint8_t hour, uint8_t minute, uint32_t gold);

#endif  // HUD_SPRITE_H
