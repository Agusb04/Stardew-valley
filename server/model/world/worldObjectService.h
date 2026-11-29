#pragma once

#include <cstdint>
#include <vector>

#include "common/constants/model/MapZone.h"
#include "common/constants/model/Position.h"
#include "server/contracts/persistence/SaveData.h"
#include "server/model/entities/chest.h"

class PlayerService;
struct MapPosition;

struct PlacedDecoration {
    uint16_t id;
    uint16_t itemId;
    Position position;
    MapZone zone{MapZone::FARM};
    bool flipped{false};  // girado (silla espejada, valla vertical, mueble a 90 grados)
};

// Dueño de los objetos colocados en el mundo: cofres y decoraciones.
class WorldObjectService {
private:
    PlayerService& players;
    std::vector<Chest> chests;
    std::vector<PlacedDecoration> decorations;
    uint16_t nextChestId{1};
    uint16_t nextDecorationId{1};

public:
    explicit WorldObjectService(PlayerService& players);

    uint16_t addChest(const Position& position, MapZone zone = MapZone::FARM);
    const std::vector<Chest>& getChests() const { return chests; }
    const std::vector<PlacedDecoration>& getDecorations() const { return decorations; }

    // Colisión del suelo de los muebles (no de la parte alta del sprite).
    bool blocksMovement(const MapPosition& from, const MapPosition& to) const;
    bool canPlaceObject(uint16_t itemId, const Position& position, MapZone zone,
                        uint16_t ignoredId = 0, bool flipped = false) const;

    bool interactWithChest(uint16_t playerId, uint16_t chestId, uint8_t playerSlot,
                           uint8_t chestSlot, uint8_t quantity, bool deposit);
    bool placeDecoration(uint16_t playerId, uint8_t slot, const Position& position,
                         MapZone zone = MapZone::FARM);
    bool moveDecoration(uint16_t decorationId, const Position& position);
    bool rotateDecoration(uint16_t decorationId, MapZone zone);
    bool moveChest(uint16_t chestId, const Position& position);
    bool removeChest(uint16_t chestId);
    bool removeDecoration(uint16_t decorationId);

    // Persistencia: un itemId == CHEST identifica al cofre.
    void collectPlacedObjects(std::vector<PlacedObjectSave>& out) const;
    void restore(const std::vector<PlacedObjectSave>& objects);
};
