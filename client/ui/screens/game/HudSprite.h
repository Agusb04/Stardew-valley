#ifndef HUD_SPRITE_H
#define HUD_SPRITE_H

#include <QImage>
#include <cstdint>
#include <memory>

#include "SDL2pp/SDL2pp.hh"

// Compone el reloj/oro y, por separado, las barras de vida y energía. Cada textura se regenera
// solo cuando cambian sus propios datos, para que no parpadeen con los snapshots.
class HudSprite {
public:
    static constexpr int WIDTH = 284;
    static constexpr int HEIGHT = 296;
    static constexpr int BARS_WIDTH = 96;
    static constexpr int BARS_HEIGHT = 190;

    void load(SDL2pp::Renderer& renderer);
    SDL2pp::Texture* get(uint16_t day, uint8_t hour, uint8_t minute, uint32_t gold);
    SDL2pp::Texture* getBars(uint16_t hp, uint16_t maxHp, uint16_t energy, uint16_t maxEnergy);
    void shutdown();

private:
    struct ClockKey {
        uint16_t day;
        uint8_t hour;
        uint8_t minute;
        uint32_t gold;
        bool operator==(const ClockKey&) const = default;
    };

    struct BarsKey {
        uint16_t hp;
        uint16_t maxHp;
        uint16_t energy;
        uint16_t maxEnergy;
        bool operator==(const BarsKey&) const = default;
    };

    SDL2pp::Renderer* renderer_ = nullptr;
    ClockKey clockKey_{};
    BarsKey barsKey_{};
    std::unique_ptr<SDL2pp::Texture> texture_;
    std::unique_ptr<SDL2pp::Texture> barsTexture_;
};

QImage renderHudImage(uint16_t day, uint8_t hour, uint8_t minute, uint32_t gold);
QImage renderBarsImage(uint16_t hp, uint16_t maxHp, uint16_t energy, uint16_t maxEnergy);

#endif  // HUD_SPRITE_H
