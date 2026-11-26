#ifndef COMMUNITY_CENTER_H
#define COMMUNITY_CENTER_H

#include <array>
#include <cstdint>
#include <map>
#include <set>
#include <tuple>
#include <unordered_map>
#include <vector>

#include "common/config/game_config.h"
#include "common/constants/model/BundleId.h"
#include "common/constants/model/EnemyType.h"
#include "common/constants/model/ItemId.h"
#include "common/constants/model/QualityLevel.h"
#include "common/snapshots/CommunityCenterDTO.h"
#include "server/contracts/persistence/SaveData.h"

struct BundleRequirement {
    ItemId itemId;
    uint8_t required{0};
    uint8_t donated{0};
    QualityLevel minimumQuality{QualityLevel::BASE};
};

struct BundleState {
    BundleId id;
    bool completed{false};
    std::vector<BundleRequirement> requirements;
    uint32_t progress{0};
    uint32_t required{0};
};

struct BundleEvent {
    bool completedBundle{false};
    bool allCompleted{false};
};

struct BundleDonation {
    bool accepted{false};
    uint8_t consumed{0};
    BundleEvent event;
};

struct MoneyDonation {
    bool accepted{false};
    uint32_t consumed{0};
    BundleEvent event;
};

class CommunityCenter {
private:
    struct VampirePairProgress {
        bool male{false};
        bool female{false};
    };

    struct DungeonAttempt {
        uint8_t level{0};
        bool skullPresent{false};
        bool tookDamage{false};
        bool active{false};
    };

    struct VampirePairKey {
        uint8_t level;
        uint16_t idA;
        uint16_t idB;

        bool operator<(const VampirePairKey& other) const {
            return std::tie(level, idA, idB) < std::tie(other.level, other.idA, other.idB);
        }
    };

    uint32_t moneyRequired;
    uint8_t skeletonStreakRequired;
    uint8_t orcHordeKillsRequired;
    std::array<BundleState, BUNDLE_COUNT> bundles;
    std::set<uint8_t> skeletonLevels;
    std::map<VampirePairKey, VampirePairProgress> vampirePairs;
    std::unordered_map<uint16_t, uint8_t> orcKillsByHorde;
    bool skullSurvived{false};
    std::unordered_map<uint16_t, DungeonAttempt> attempts;

    BundleState& bundle(BundleId id);
    const BundleState& bundle(BundleId id) const;
    BundleEvent eventFor(bool justCompleted) const;
    void refreshProgress(BundleId id);
    bool hasConsecutiveSkeletons() const;
    bool hasCompleteVampirePair() const;
    bool hasCompleteOrcGroup() const;

public:
    explicit CommunityCenter(const CommunityConfig& config);

    uint8_t acceptedItemQuantity(BundleId id, ItemId itemId, QualityLevel quality,
                                 uint8_t available) const;
    BundleDonation donateItem(BundleId id, ItemId itemId, QualityLevel quality, uint8_t quantity);
    uint32_t remainingMoney() const;
    MoneyDonation donateMoney(uint32_t amount);

    BundleEvent registerSkeletonKill(uint8_t dungeonLevel);
    BundleEvent registerVampireKill(uint8_t dungeonLevel, uint16_t enemyId, uint16_t partnerId,
                                    EnemyType type);
    BundleEvent registerOrcKill(uint16_t hordeId);
    BundleEvent registerSkullSurvived();

    void enterDungeonLevel(uint16_t playerId, uint8_t level, bool skullPresent);
    void registerPlayerDamage(uint16_t playerId);
    BundleEvent leaveDungeonLevel(uint16_t playerId);
    // Traslada el intento de mazmorra en curso al id que usa el jugador al reconectar.
    void remapPlayerId(uint16_t oldId, uint16_t newId);
    // Cheat: marca un bundle como completo y devuelve el evento correspondiente.
    BundleEvent forceCompleteBundle(BundleId id);

    bool isCompleted(BundleId id) const;
    bool allCompleted() const;
    const BundleState& getBundle(BundleId id) const;
    CommunityCenterDTO toDTO() const;

    // Persistencia. Los intentos de mazmorra en curso (`attempts`) son transitorios y no se
    // guardan.
    CommunityCenterSave toSave() const;
    // Reemplaza el progreso. Lanza SaveError ante datos inválidos (el estado queda como estaba).
    void restore(const CommunityCenterSave& save);
};

#endif  // COMMUNITY_CENTER_H
