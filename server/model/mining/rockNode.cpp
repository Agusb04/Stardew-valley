#include "server/model/mining/rockNode.h"

namespace {

bool rollChance(std::mt19937& rng, float probability) {
    if (probability <= 0.0f)
        return false;
    if (probability >= 1.0f)
        return true;

    std::uniform_real_distribution<float> dist(0.0f, 1.0f);
    return dist(rng) < probability;
}

}  // namespace

RockNode::RockNode(uint16_t id, MineralType mineral, Position position,
                   const MaterialConfig& config):
        id(id),
        mineral(mineral),
        position(position),
        requiredHits(static_cast<float>(config.required_hits)),
        breakProbability(config.break_probability),
        orcHordeProbability(config.orc_horde_probability) {}

MiningResult RockNode::hit(float playerEffectiveness, std::mt19937& rng) {
    MiningResult result;
    result.mineral = mineral;
    result.success = false;
    result.destroyed = false;
    result.triggeredOrcHorde = false;

    if (isMined)
        return result;

    // Se aplica la efectividad del jugador (si vida <= 20%, suma 0.5 por golpe)
    currentHits += playerEffectiveness;
    if (currentHits < requiredHits)
        return result;

    isMined = true;

    // Algunos minerales se rompen y se pierden (lapislázuli)
    if (rollChance(rng, breakProbability)) {
        result.destroyed = true;
        return result;
    }

    // Algunos minerales atraen una manada de orcos (plata)
    result.triggeredOrcHorde = rollChance(rng, orcHordeProbability);
    result.success = true;
    return result;
}
