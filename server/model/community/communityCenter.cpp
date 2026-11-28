#include "server/model/community/communityCenter.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <numeric>
#include <set>
#include <unordered_map>
#include <utility>
#include <vector>

#include "common/constants/model/DungeonLimits.h"
#include "server/contracts/persistence/SaveError.h"

namespace {

constexpr uint8_t COMBAT_CONDITIONS_REQUIRED = 4;

std::size_t bundleIndex(BundleId id) { return static_cast<std::size_t>(id); }

BundleState makeItemBundle(BundleId id, std::vector<BundleRequirement> requirements) {
    const uint32_t required =
            std::accumulate(requirements.begin(), requirements.end(), uint32_t{0},
                            [](uint32_t total, const BundleRequirement& requirement) {
                                return total + requirement.required;
                            });
    return BundleState{id, false, std::move(requirements), 0, required};
}

std::vector<BundleRequirement> toRequirements(const std::vector<BundleItemConfig>& items) {
    std::vector<BundleRequirement> requirements;
    requirements.reserve(items.size());
    std::transform(items.begin(), items.end(), std::back_inserter(requirements),
                   [](const BundleItemConfig& item) {
                       return BundleRequirement{item.item, item.quantity, 0, item.min_quality};
                   });
    return requirements;
}

bool isVampire(EnemyType type) {
    return type == EnemyType::VAMPIRE_MALE || type == EnemyType::VAMPIRE_FEMALE;
}

}  // namespace

CommunityCenter::CommunityCenter(const CommunityConfig& config):
        moneyRequired(config.money_required),
        skeletonStreakRequired(config.skeleton_streak),
        orcHordeKillsRequired(config.orc_horde_kills) {
    bundles[bundleIndex(BundleId::CROPS)] =
            makeItemBundle(BundleId::CROPS, toRequirements(config.crops));
    bundles[bundleIndex(BundleId::METALS)] =
            makeItemBundle(BundleId::METALS, toRequirements(config.metals));
    bundles[bundleIndex(BundleId::ANIMAL_PRODUCTS)] =
            makeItemBundle(BundleId::ANIMAL_PRODUCTS, toRequirements(config.animal_products));
    bundles[bundleIndex(BundleId::COMBAT)] =
            BundleState{BundleId::COMBAT, false, {}, 0, COMBAT_CONDITIONS_REQUIRED};
    bundles[bundleIndex(BundleId::MONEY)] =
            BundleState{BundleId::MONEY, false, {}, 0, moneyRequired};
}

BundleState& CommunityCenter::bundle(BundleId id) { return bundles[bundleIndex(id)]; }

const BundleState& CommunityCenter::bundle(BundleId id) const { return bundles[bundleIndex(id)]; }

BundleEvent CommunityCenter::eventFor(bool justCompleted) const {
    return BundleEvent{justCompleted, allCompleted()};
}

void CommunityCenter::refreshProgress(BundleId id) {
    BundleState& state = bundle(id);
    if (state.completed)
        return;

    switch (id) {
        case BundleId::CROPS:
        case BundleId::METALS:
        case BundleId::ANIMAL_PRODUCTS: {
            uint32_t donated = 0;
            uint32_t required = 0;
            for (const BundleRequirement& requirement: state.requirements) {
                donated += requirement.donated;
                required += requirement.required;
            }
            state.progress = donated;
            state.required = required;
            if (state.progress >= state.required) {
                state.completed = true;
            }
            break;
        }
        case BundleId::COMBAT: {
            uint8_t conditions = 0;
            if (hasConsecutiveSkeletons()) {
                ++conditions;
            }
            if (hasCompleteVampirePair()) {
                ++conditions;
            }
            if (hasCompleteOrcGroup()) {
                ++conditions;
            }
            if (skullSurvived) {
                ++conditions;
            }
            state.progress = conditions;
            state.required = COMBAT_CONDITIONS_REQUIRED;
            state.completed = conditions >= COMBAT_CONDITIONS_REQUIRED;
            break;
        }
        case BundleId::MONEY:
            state.required = moneyRequired;
            state.completed = state.progress >= moneyRequired;
            break;
    }
}

bool CommunityCenter::hasConsecutiveSkeletons() const {
    for (const uint8_t level: skeletonLevels) {
        bool found = true;
        for (uint8_t offset = 0; offset < skeletonStreakRequired; ++offset) {
            const uint16_t candidate = static_cast<uint16_t>(level) + offset;
            if (candidate > DUNGEON_MAX_LEVEL ||
                skeletonLevels.count(static_cast<uint8_t>(candidate)) == 0) {
                found = false;
                break;
            }
        }
        if (found) {
            return true;
        }
    }
    return false;
}

bool CommunityCenter::hasCompleteVampirePair() const {
    return std::any_of(vampirePairs.begin(), vampirePairs.end(),
                       [](const auto& entry) { return entry.second.male && entry.second.female; });
}

bool CommunityCenter::hasCompleteOrcGroup() const {
    return std::any_of(orcKillsByHorde.begin(), orcKillsByHorde.end(),
                       [this](const auto& entry) { return entry.second >= orcHordeKillsRequired; });
}

uint8_t CommunityCenter::acceptedItemQuantity(BundleId id, ItemId itemId, QualityLevel quality,
                                              uint8_t available) const {
    const BundleState& state = bundle(id);
    if (state.completed || available == 0) {
        return 0;
    }

    for (const BundleRequirement& requirement: state.requirements) {
        if (requirement.itemId != itemId || quality < requirement.minimumQuality) {
            continue;
        }
        const uint8_t remaining = static_cast<uint8_t>(requirement.required - requirement.donated);
        return std::min(available, remaining);
    }
    return 0;
}

BundleDonation CommunityCenter::donateItem(BundleId id, ItemId itemId, QualityLevel quality,
                                           uint8_t quantity) {
    BundleDonation donation;
    const uint8_t accepted = acceptedItemQuantity(id, itemId, quality, quantity);
    if (accepted == 0) {
        return donation;
    }

    BundleState& state = bundle(id);
    const bool wasCompleted = state.completed;
    auto requirement = std::find_if(state.requirements.begin(), state.requirements.end(),
                                    [itemId, quality](const BundleRequirement& candidate) {
                                        return candidate.itemId == itemId &&
                                               quality >= candidate.minimumQuality;
                                    });
    if (requirement != state.requirements.end()) {
        requirement->donated = static_cast<uint8_t>(requirement->donated + accepted);
    }
    refreshProgress(id);

    donation.accepted = true;
    donation.consumed = accepted;
    donation.event = eventFor(!wasCompleted && state.completed);
    return donation;
}

uint32_t CommunityCenter::remainingMoney() const {
    const BundleState& state = bundle(BundleId::MONEY);
    if (state.completed || state.progress >= state.required) {
        return 0;
    }
    return state.required - state.progress;
}

MoneyDonation CommunityCenter::donateMoney(uint32_t amount) {
    MoneyDonation donation;
    const uint32_t remaining = remainingMoney();
    if (remaining == 0 || amount == 0) {
        return donation;
    }

    BundleState& state = bundle(BundleId::MONEY);
    const bool wasCompleted = state.completed;
    const uint32_t consumed = std::min(amount, remaining);
    state.progress += consumed;
    refreshProgress(BundleId::MONEY);

    donation.accepted = true;
    donation.consumed = consumed;
    donation.event = eventFor(!wasCompleted && state.completed);
    return donation;
}

BundleEvent CommunityCenter::registerSkeletonKill(uint8_t dungeonLevel) {
    const BundleState& state = bundle(BundleId::COMBAT);
    if (state.completed) {
        return eventFor(false);
    }

    const bool wasCompleted = state.completed;
    skeletonLevels.insert(dungeonLevel);
    refreshProgress(BundleId::COMBAT);
    return eventFor(!wasCompleted && state.completed);
}

BundleEvent CommunityCenter::registerVampireKill(uint8_t dungeonLevel, uint16_t enemyId,
                                                 uint16_t partnerId, EnemyType type) {
    const BundleState& state = bundle(BundleId::COMBAT);
    if (state.completed || !isVampire(type)) {
        return eventFor(false);
    }

    const bool wasCompleted = state.completed;
    const uint16_t first = std::min(enemyId, partnerId);
    const uint16_t second = std::max(enemyId, partnerId);
    VampirePairProgress& pair = vampirePairs[VampirePairKey{dungeonLevel, first, second}];
    if (type == EnemyType::VAMPIRE_MALE) {
        pair.male = true;
    } else {
        pair.female = true;
    }
    refreshProgress(BundleId::COMBAT);
    return eventFor(!wasCompleted && state.completed);
}

BundleEvent CommunityCenter::registerOrcKill(uint16_t hordeId) {
    const BundleState& state = bundle(BundleId::COMBAT);
    if (state.completed) {
        return eventFor(false);
    }

    const bool wasCompleted = state.completed;
    uint8_t& kills = orcKillsByHorde[hordeId];
    if (kills < UINT8_MAX) {
        ++kills;
    }
    refreshProgress(BundleId::COMBAT);
    return eventFor(!wasCompleted && state.completed);
}

BundleEvent CommunityCenter::registerSkullSurvived() {
    const BundleState& state = bundle(BundleId::COMBAT);
    if (state.completed || skullSurvived) {
        return eventFor(false);
    }

    const bool wasCompleted = state.completed;
    skullSurvived = true;
    refreshProgress(BundleId::COMBAT);
    return eventFor(!wasCompleted && state.completed);
}

void CommunityCenter::enterDungeonLevel(uint16_t playerId, uint8_t level, bool skullPresent) {
    DungeonAttempt& attempt = attempts[playerId];
    if (attempt.active && attempt.level == level) {
        attempt.skullPresent = attempt.skullPresent || skullPresent;
        return;
    }
    attempt = DungeonAttempt{level, skullPresent, false, true};
}

void CommunityCenter::registerPlayerDamage(uint16_t playerId) {
    const auto attempt = attempts.find(playerId);
    if (attempt != attempts.end() && attempt->second.active) {
        attempt->second.tookDamage = true;
    }
}

BundleEvent CommunityCenter::leaveDungeonLevel(uint16_t playerId) {
    const auto attempt = attempts.find(playerId);
    if (attempt == attempts.end() || !attempt->second.active) {
        return eventFor(false);
    }

    const bool survivedSkull = attempt->second.skullPresent && !attempt->second.tookDamage;
    attempts.erase(attempt);
    if (!survivedSkull) {
        return eventFor(false);
    }
    return registerSkullSurvived();
}

BundleEvent CommunityCenter::forceCompleteBundle(BundleId id) {
    BundleState& state = bundle(id);
    const bool wasCompleted = state.completed;

    if (!wasCompleted) {
        // El cheat marca el bundle directamente: no falsifica eventos de combate ni
        // donaciones. Los refresh* respetan un bundle ya completo.
        state.progress = state.required;
        state.completed = true;
    }

    return eventFor(!wasCompleted);
}

void CommunityCenter::remapPlayerId(uint16_t oldId, uint16_t newId) {
    if (oldId == newId)
        return;

    const auto it = attempts.find(oldId);
    if (it == attempts.end())
        return;

    const DungeonAttempt attempt = it->second;
    attempts.erase(it);
    attempts[newId] = attempt;
}

bool CommunityCenter::isCompleted(BundleId id) const { return bundle(id).completed; }

bool CommunityCenter::allCompleted() const {
    return std::all_of(bundles.begin(), bundles.end(),
                       [](const BundleState& state) { return state.completed; });
}

const BundleState& CommunityCenter::getBundle(BundleId id) const { return bundle(id); }

CommunityCenterDTO CommunityCenter::toDTO() const {
    CommunityCenterDTO dto;
    dto.bundles.reserve(bundles.size());
    for (const BundleState& state: bundles) {
        BundleProgressDTO progress{static_cast<uint8_t>(state.id), state.completed, state.progress,
                                   state.required};
        progress.requirements.reserve(state.requirements.size());
        std::transform(state.requirements.begin(), state.requirements.end(),
                       std::back_inserter(progress.requirements),
                       [](const BundleRequirement& requirement) {
                           return BundleRequirementDTO{
                                   static_cast<uint16_t>(requirement.itemId), requirement.required,
                                   requirement.donated,
                                   static_cast<uint8_t>(requirement.minimumQuality)};
                       });
        dto.bundles.push_back(std::move(progress));
    }
    dto.allCompleted = allCompleted();
    return dto;
}

CommunityCenterSave CommunityCenter::toSave() const {
    CommunityCenterSave save;
    for (const BundleState& state: bundles) {
        BundleSave bundleSave;
        bundleSave.id = static_cast<uint8_t>(state.id);
        bundleSave.completed = state.completed;
        bundleSave.progress = state.progress;
        for (const BundleRequirement& requirement: state.requirements) {
            bundleSave.donated.push_back(requirement.donated);
        }
        save.bundles.push_back(std::move(bundleSave));
    }
    save.skeletonLevels.assign(skeletonLevels.begin(), skeletonLevels.end());
    for (const auto& [key, progress]: vampirePairs) {
        save.vampirePairs.push_back(
                VampirePairSave{key.level, key.idA, key.idB, progress.male, progress.female});
    }
    for (const auto& [hordeId, kills]: orcKillsByHorde) {
        save.orcKills.push_back(HordeKillsSave{hordeId, kills});
    }
    std::sort(
            save.orcKills.begin(), save.orcKills.end(),
            [](const HordeKillsSave& a, const HordeKillsSave& b) { return a.hordeId < b.hordeId; });
    save.skullSurvived = skullSurvived;
    return save;
}

void CommunityCenter::restore(const CommunityCenterSave& save) {
    // Se valida y arma todo aparte; recién al final se reemplaza el estado.
    auto restoredBundles = bundles;
    std::set<uint8_t> seen;
    for (const BundleSave& bundleSave: save.bundles) {
        if (bundleSave.id >= BUNDLE_COUNT || !seen.insert(bundleSave.id).second) {
            throw SaveError("Guardado inválido: bundle desconocido o repetido");
        }
        BundleState& state = restoredBundles[bundleSave.id];
        if (bundleSave.donated.size() != state.requirements.size()) {
            throw SaveError("Guardado inválido: requisitos de bundle no coinciden");
        }
        for (std::size_t i = 0; i < state.requirements.size(); ++i) {
            if (bundleSave.donated[i] > state.requirements[i].required) {
                throw SaveError("Guardado inválido: donación mayor a lo requerido");
            }
            state.requirements[i].donated = bundleSave.donated[i];
        }
        state.completed = bundleSave.completed;
        state.progress = bundleSave.progress;
    }

    std::map<VampirePairKey, VampirePairProgress> restoredPairs;
    for (const VampirePairSave& pair: save.vampirePairs) {
        restoredPairs[VampirePairKey{pair.level, pair.idA, pair.idB}] =
                VampirePairProgress{pair.male, pair.female};
    }
    std::unordered_map<uint16_t, uint8_t> restoredOrcs;
    for (const HordeKillsSave& horde: save.orcKills) {
        restoredOrcs[horde.hordeId] = horde.kills;
    }

    bundles = restoredBundles;
    skeletonLevels = std::set<uint8_t>(save.skeletonLevels.begin(), save.skeletonLevels.end());
    vampirePairs = std::move(restoredPairs);
    orcKillsByHorde = std::move(restoredOrcs);
    skullSurvived = save.skullSurvived;
    attempts.clear();
}
