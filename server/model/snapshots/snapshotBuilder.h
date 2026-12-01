#pragma once

#include <cstdint>
#include <optional>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "common/snapshots/Snapshot.h"
#include "server/model/community/communityCenter.h"
#include "server/model/dungeon/dungeon.h"
#include "server/model/entities/chest.h"
#include "server/model/entities/player.h"
#include "server/model/farming/farm.h"
#include "server/model/gameWorld.h"
#include "server/model/items/groundItem.h"

struct SnapshotContext {
    uint32_t tickId{0};
    uint16_t dayNumber{1};
    uint8_t hour{6};
    uint8_t minute{0};
    std::string_view mapId;
    bool isDayEnding{false};
    bool isGameWon{false};
    bool cheatsEnabled{true};
    const CommunityCenter& communityCenter;
    const std::unordered_map<uint16_t, Player>& players;
    const std::unordered_set<uint16_t>& connectedPlayers;
    const Farm& farm;
    const Dungeon& dungeon;
    const std::vector<GroundItem>& groundItems;
    const std::vector<Chest>& chests;
    const std::vector<PlacedDecoration>& decorations;
};

class SnapshotBuilder {
public:
    explicit SnapshotBuilder(SnapshotContext context);

    Snapshot build(std::optional<uint16_t> viewerId = std::nullopt,
                   bool includeDisconnected = true) const;

private:
    SnapshotContext context;

    void appendPlayers(Snapshot& snapshot, std::optional<uint16_t> viewerId,
                       bool includeDisconnected) const;
    void appendFarm(Snapshot& snapshot) const;
    void appendDungeon(Snapshot& snapshot) const;
    void appendChests(Snapshot& snapshot) const;
    void appendDecorations(Snapshot& snapshot) const;
    void appendGroundItems(Snapshot& snapshot) const;
};
