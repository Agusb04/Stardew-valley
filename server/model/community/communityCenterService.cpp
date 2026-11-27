#include "server/model/community/communityCenterService.h"

#include <algorithm>
#include <string>

#include "common/constants/model/AnimalType.h"
#include "common/constants/model/ItemId.h"
#include "common/constants/model/PointOfInterest.h"
#include "server/contracts/persistence/SaveError.h"
#include "server/model/entities/player.h"
#include "server/model/farming/farm.h"
#include "server/model/items/groundItemService.h"
#include "server/model/items/itemFactory.h"
#include "server/model/map/gameMap.h"
#include "server/model/merchants/npcInteractionService.h"
#include "server/model/players/playerService.h"
#include "server/model/social/chatService.h"

namespace {

constexpr float COMMUNITY_CENTER_INTERACTION_RADIUS = 5.0f;
constexpr uint16_t NPC_SENDER_ID = 0;
constexpr const char* COMMUNITY_CENTER_SENDER_NAME = "Centro comunitario";
constexpr float MARKET_REWARD_BUY_MULTIPLIER = 0.5f;
constexpr float MARKET_REWARD_SELL_MULTIPLIER = 2.0f;
constexpr float DEFAULT_PRICE_MULTIPLIER = 1.0f;

std::string bundleName(BundleId id) {
    switch (id) {
        case BundleId::CROPS:
            return "Cultivos";
        case BundleId::METALS:
            return "Metales";
        case BundleId::ANIMAL_PRODUCTS:
            return "Productos animales";
        case BundleId::COMBAT:
            return "Pelea";
        case BundleId::MONEY:
            return "Dinero";
    }
    return "Desconocido";
}

}  // namespace

CommunityCenterService::CommunityCenterService(const GameConfig& config,
                                               PlayerService& playerService, Farm& farm,
                                               GameMap& gameMap, GroundItemService& groundItems,
                                               ChatService& chat,
                                               NpcInteractionService& npcInteractions):
        playerService(playerService),
        gameMap(gameMap),
        chat(chat),
        npcInteractions(npcInteractions),
        rewards(config, playerService, farm, gameMap, groundItems),
        communityCenter(config.community) {}

CommunityCenter& CommunityCenterService::getCommunityCenter() { return communityCenter; }

const CommunityCenter& CommunityCenterService::getCommunityCenter() const {
    return communityCenter;
}

bool CommunityCenterService::isNearCommunityCenter(const Player& player) const {
    const MapPosition position = player.getMapPosition();
    if (position.zone != MapZone::COMMUNITY_CENTER) {
        return false;
    }
    return GameMap::isInInteractionRange(
            position, gameMap.getPoiPosition(PointOfInterest::COMMUNITY_CENTER_ENTRANCE),
            COMMUNITY_CENTER_INTERACTION_RADIUS);
}

void CommunityCenterService::notifyPlayer(uint16_t playerId, const std::string& message) {
    chat.addPrivate(NPC_SENDER_ID, COMMUNITY_CENTER_SENDER_NAME, playerId, message);
}

void CommunityCenterService::notifyAll(const std::string& message) {
    for (const auto& [id, player]: playerService.getPlayers()) {
        chat.addPrivate(NPC_SENDER_ID, COMMUNITY_CENTER_SENDER_NAME, id, message);
    }
}

std::string CommunityCenterService::status() const {
    std::string message = "Centro comunitario:";
    for (uint8_t i = 0; i < BUNDLE_COUNT; ++i) {
        const BundleId id = static_cast<BundleId>(i);
        const BundleState& bundleState = communityCenter.getBundle(id);
        message += "\n- " + bundleName(id) + ": " + std::to_string(bundleState.progress) + "/" +
                   std::to_string(bundleState.required);
        if (bundleState.completed) {
            message += " (completo)";
        }
    }
    return message;
}

bool CommunityCenterService::inspectCommunityCenter(uint16_t playerId) {
    const Player* player = playerService.getPlayer(playerId);
    if (player == nullptr || !playerService.isPlayerConnected(playerId)) {
        return false;
    }
    if (!isNearCommunityCenter(*player)) {
        notifyPlayer(playerId, "Estás demasiado lejos del centro comunitario.");
        return false;
    }
    notifyPlayer(playerId, status());
    return true;
}

CommunityCenterService::DonationOutcome CommunityCenterService::donateBundleItem(uint16_t playerId,
                                                                                 BundleId bundle,
                                                                                 uint8_t slot,
                                                                                 uint8_t quantity) {
    Player* player = playerService.getPlayer(playerId);
    if (player == nullptr || !playerService.isPlayerConnected(playerId) || quantity == 0 ||
        static_cast<uint8_t>(bundle) >= BUNDLE_COUNT) {
        return {};
    }
    if (!isNearCommunityCenter(*player)) {
        notifyPlayer(playerId, "Estás demasiado lejos del centro comunitario.");
        return {};
    }

    const auto stack = player->getInventorySlot(slot);
    if (!stack.has_value() || stack->item.isTool) {
        return {};
    }

    const ItemId itemId = static_cast<ItemId>(stack->item.id);
    const uint8_t available = std::min(quantity, stack->quantity);
    const uint8_t accepted =
            communityCenter.acceptedItemQuantity(bundle, itemId, stack->item.quality, available);
    if (accepted == 0) {
        notifyPlayer(playerId, "Ese ítem no pertenece al set seleccionado.");
        return {};
    }
    if (!player->removeItem(slot, accepted)) {
        return {};
    }

    const BundleDonation donation =
            communityCenter.donateItem(bundle, itemId, stack->item.quality, accepted);
    if (!donation.accepted) {
        return {};
    }

    notifyPlayer(playerId,
                 "Donaste " + std::to_string(donation.consumed) + " " + stack->item.name + ".");
    const bool allCompleted = handleBundleEvent(bundle, donation.event);
    return {true, allCompleted};
}

CommunityCenterService::DonationOutcome CommunityCenterService::donateMoney(uint16_t playerId,
                                                                            uint32_t amount) {
    Player* player = playerService.getPlayer(playerId);
    if (player == nullptr || !playerService.isPlayerConnected(playerId) || amount == 0) {
        return {};
    }
    if (!isNearCommunityCenter(*player)) {
        notifyPlayer(playerId, "Estás demasiado lejos del centro comunitario.");
        return {};
    }

    const uint32_t toDonate = std::min(amount, communityCenter.remainingMoney());
    if (toDonate == 0 || player->getGoldenCoins() < toDonate) {
        return {};
    }
    if (!player->deductGoldenCoins(toDonate)) {
        return {};
    }

    const MoneyDonation donation = communityCenter.donateMoney(toDonate);
    if (!donation.accepted) {
        return {};
    }

    notifyPlayer(playerId, "Donaste " + std::to_string(donation.consumed) + " monedas.");
    const bool allCompleted = handleBundleEvent(BundleId::MONEY, donation.event);
    return {true, allCompleted};
}

bool CommunityCenterService::handleBundleEvent(BundleId id, const BundleEvent& event) {
    if (!event.completedBundle) {
        return false;
    }
    applyBundleReward(id);
    notifyAll("¡Se completó el set de " + bundleName(id) + "!");
    return event.allCompleted;
}

void CommunityCenterService::onDayAdvanced(uint32_t day) {
    if (marketRewardPending) {
        marketRewardPending = false;
        marketRewardActive = true;
        marketRewardDay = day;
    } else if (marketRewardActive && day != marketRewardDay) {
        marketRewardActive = false;
    }
    updateMarketModifiers();
}

void CommunityCenterService::restoreMarketRewardState(bool pending, bool active, uint32_t rewardDay,
                                                      uint32_t currentDay) {
    if (pending && active) {
        throw SaveError("Guardado inválido: recompensa de mercado pendiente y activa a la vez");
    }
    if (active && rewardDay != currentDay) {
        throw SaveError("Guardado inválido: día de recompensa de mercado inconsistente");
    }

    marketRewardPending = pending;
    marketRewardActive = active;
    marketRewardDay = rewardDay;
    updateMarketModifiers();
}

void CommunityCenterService::applyBundleReward(BundleId id) {
    if (id == BundleId::MONEY) {
        marketRewardPending = true;
        return;
    }
    rewards.apply(id);
}

void CommunityCenterService::updateMarketModifiers() {
    const float buyMultiplier =
            marketRewardActive ? MARKET_REWARD_BUY_MULTIPLIER : DEFAULT_PRICE_MULTIPLIER;
    const float sellMultiplier =
            marketRewardActive ? MARKET_REWARD_SELL_MULTIPLIER : DEFAULT_PRICE_MULTIPLIER;
    npcInteractions.setMarketModifiers(buyMultiplier, sellMultiplier);
}
