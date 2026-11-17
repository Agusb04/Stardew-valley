#pragma once

#include <cstdint>
#include <string>

#include "common/config/game_config.h"
#include "common/constants/model/BundleId.h"
#include "server/model/community/communityCenter.h"

class ChatService;
class Farm;
class GameMap;
class GroundItemService;
class NpcInteractionService;
class Player;
class PlayerService;
struct ItemStack;

class CommunityCenterService {
public:
    struct DonationOutcome {
        bool success{false};
        bool allCompleted{false};
    };

    CommunityCenterService(const GameConfig& config, PlayerService& playerService, Farm& farm,
                           GameMap& gameMap, GroundItemService& groundItems, ChatService& chat,
                           NpcInteractionService& npcInteractions);

    CommunityCenter& getCommunityCenter();
    const CommunityCenter& getCommunityCenter() const;

    bool inspectCommunityCenter(uint16_t playerId);
    DonationOutcome donateBundleItem(uint16_t playerId, BundleId bundle, uint8_t slot,
                                     uint8_t quantity);
    DonationOutcome donateMoney(uint16_t playerId, uint32_t amount);

    bool handleBundleEvent(BundleId id, const BundleEvent& event);
    void onDayAdvanced(uint32_t day);
    bool isMarketRewardPending() const { return marketRewardPending; }
    bool isMarketRewardActive() const { return marketRewardActive; }
    uint32_t getMarketRewardDay() const { return marketRewardDay; }
    void restoreMarketRewardState(bool pending, bool active, uint32_t rewardDay,
                                  uint32_t currentDay);

private:
    const GameConfig& config;
    PlayerService& playerService;
    Farm& farm;
    GameMap& gameMap;
    GroundItemService& groundItems;
    ChatService& chat;
    NpcInteractionService& npcInteractions;
    CommunityCenter communityCenter;

    bool marketRewardPending{false};
    bool marketRewardActive{false};
    uint32_t marketRewardDay{0};

    bool isNearCommunityCenter(const Player& player) const;
    void notifyPlayer(uint16_t playerId, const std::string& message);
    void notifyAll(const std::string& message);
    std::string status() const;
    void applyBundleReward(BundleId id);
    void giveItemToAll(const ItemStack& stack);
    void giveGoldToAll(uint32_t amount);
    void giveAnimalReward();
    void updateMarketModifiers();
};
