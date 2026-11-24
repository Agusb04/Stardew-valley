#ifndef ENTITY_RENDERER_H
#define ENTITY_RENDERER_H

#include <QImage>
#include <cstdint>
#include <unordered_map>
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
    QImage entityImage(EntityType type, uint8_t subType, uint8_t state, int frame);
    const std::vector<QImage>& enemyFrames(uint8_t subType, uint8_t state);
    QImage groundImage(const GroundItemDTO& item) const;
    SDL2pp::Texture* texture(uint64_t key, const QImage& image);

    std::unordered_map<uint32_t, std::vector<QImage>> enemyFrames_;
    std::unordered_map<uint16_t, float> deathStart_;
    SDL2pp::Renderer* renderer_ = nullptr;
    TextureCache cache_;
};

#endif  // ENTITY_RENDERER_H
