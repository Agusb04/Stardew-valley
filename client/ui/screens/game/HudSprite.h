#ifndef HUD_SPRITE_H
#define HUD_SPRITE_H

#include <QImage>
#include <cstdint>
#include <memory>

#include "SDL2pp/SDL2pp.hh"

// Compone el HUD del reloj sobre una QImage y lo sube a SDL. Se actualiza solo cuando cambian
// día/hora/minuto/oro/vida/energía, para que no parpadee con los snapshots.
class HudSprite {
public:
    static constexpr int WIDTH = 284;
    static constexpr int HEIGHT = 296;

    void load(SDL2pp::Renderer& renderer);
    SDL2pp::Texture* get(uint16_t day, uint8_t hour, uint8_t minute, uint32_t gold, uint16_t hp,
                         uint16_t maxHp, uint16_t energy, uint16_t maxEnergy);
    void shutdown();

private:
    // Todo lo que se dibuja en el HUD. Si algo cambia, se regenera la textura.
    struct Key {
        uint16_t day;
        uint8_t hour;
        uint8_t minute;
        uint32_t gold;
        uint16_t hp;
        uint16_t maxHp;
        uint16_t energy;
        uint16_t maxEnergy;
        bool operator==(const Key&) const = default;
    };

    SDL2pp::Renderer* renderer_ = nullptr;
    Key key_{};
    std::unique_ptr<SDL2pp::Texture> texture_;
};

QImage renderHudImage(uint16_t day, uint8_t hour, uint8_t minute, uint32_t gold, uint16_t hp,
                      uint16_t maxHp, uint16_t energy, uint16_t maxEnergy);

#endif  // HUD_SPRITE_H
