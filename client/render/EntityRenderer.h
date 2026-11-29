#ifndef ENTITY_RENDERER_H
#define ENTITY_RENDERER_H

#include <QImage>
#include <cstdint>
#include <functional>
#include <unordered_map>
#include <vector>

#include "SDL2pp/SDL2pp.hh"
#include "TextureCache.h"
#include "common/constants/model/EntityType.h"
#include "common/snapshots/EntityDTO.h"
#include "common/snapshots/GroundItemDTO.h"
#include "render/Camera.h"

class EntityRenderer {
public:
    bool load(SDL2pp::Renderer& renderer);
    void render(SDL2pp::Renderer& renderer, const Camera& camera, const SDL2pp::Point& viewport,
                const std::vector<EntityDTO>& entities, const std::vector<GroundItemDTO>& items);
    // Descarta el estado de animación entre partidas; conserva las texturas en caché.
    void reset();
    void shutdown();

private:
    QImage entityImage(EntityType type, uint16_t subType, uint8_t state, int frame);
    const std::vector<QImage>& enemyFrames(uint8_t subType, uint8_t state);
    QImage groundImage(const GroundItemDTO& item) const;
    // La imagen se arma solo si la textura no está en caché: decodificar el PNG en cada frame y
    // entidad hundía los FPS en la granja.
    SDL2pp::Texture* texture(uint64_t key, const std::function<QImage()>& makeImage);

    std::unordered_map<uint32_t, std::vector<QImage>> enemyFrames_;
    std::unordered_map<uint16_t, float> deathStart_;

    // Último movimiento visto de cada animal, para animarlo y espejarlo según hacia dónde camina.
    struct AnimalMotion {
        uint16_t lastX{0};
        uint16_t lastY{0};
        bool facingRight{false};
        float lastMoved{-1000.0F};
    };
    std::unordered_map<uint16_t, AnimalMotion> animalMotion_;

    // Hacia dónde miraba cada enemigo la última vez que se movió en horizontal.
    struct EnemyFacing {
        uint16_t lastX{0};
        bool facingLeft{false};
    };
    std::unordered_map<uint16_t, EnemyFacing> enemyFacing_;

    // Seguimiento de los cofres de la mazmorra para animar su apertura.
    struct ChestOpening {
        bool seenClosed{false};
        float openedAt{-1000.0F};
    };
    std::unordered_map<uint16_t, ChestOpening> chestOpenings_;

    void drawChestCoin(SDL2pp::Renderer& renderer, const Camera& camera, const SDL2pp::Rect& chest,
                       float elapsed, float now);

    // Lo que cambia cuadro a cuadro al dibujar una entidad.
    struct EntityAnimation {
        int frame{0};
        uint8_t drawState{0};
        float chestOpenElapsed{-1.0F};
    };
    EntityAnimation animate(const EntityDTO& e, EntityType type, float now);
    int enemyFrame(const EntityDTO& e, float now);
    uint8_t enemyDrawState(const EntityDTO& e);
    void animateAnimal(const EntityDTO& e, float now, EntityAnimation& animation);
    void animateChest(const EntityDTO& e, float now, EntityAnimation& animation);
    void renderEntity(SDL2pp::Renderer& renderer, const Camera& camera,
                      const SDL2pp::Point& viewport, const EntityDTO& e, float now);
    void renderGroundItem(SDL2pp::Renderer& renderer, const Camera& camera,
                          const SDL2pp::Point& viewport, const GroundItemDTO& item);
    SDL2pp::Renderer* renderer_ = nullptr;
    TextureCache cache_;
};

#endif  // ENTITY_RENDERER_H
