#ifndef ENTITY_RENDERER_H
#define ENTITY_RENDERER_H

#include <QImage>
#include <cstdint>
#include <vector>

#include "Camera.h"
#include "SDL2pp/SDL2pp.hh"
#include "TextureCache.h"
#include "common/constants/model/EntityType.h"
#include "common/snapshots/EntityDTO.h"
#include "common/snapshots/GroundItemDTO.h"
class EntityRenderer {
public:
    bool load(SDL2pp::Renderer& renderer);
    void render(SDL2pp::Renderer& renderer, const Camera& camera, const SDL2pp::Point& viewport,
                const std::vector<EntityDTO>& entities, const std::vector<GroundItemDTO>& items);
    void shutdown();

private:
    SDL2pp::Texture* entityTexture(EntityType type, uint8_t subType, uint8_t state);
    QImage loadEntityImage(EntityType type, uint8_t subType, uint8_t state);

    SDL2pp::Renderer* renderer_ = nullptr;
    TextureCache cache_;
};

#endif
