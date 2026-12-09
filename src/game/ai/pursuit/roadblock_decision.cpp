#include "game/ai/pursuit/roadblock_decision.h"
#include "game/sim/random.h"

#include <bit>

namespace nfs::ai {
void* SelectRoadblockLeader(const RoadblockLeaderInputs& inputs) {
    if (inputs.primaryGate || inputs.secondaryGate || inputs.pendingAttachment)
        return nullptr;
    if (inputs.requestDelay >= 0.0f)
        return nullptr;
    void* support = inputs.support(inputs.pursuit);
    if (!support)
        return nullptr;
    const float minimum = *inputs.minimumDelay(support);
    if (minimum > inputs.elapsed)
        return nullptr;
    return inputs.leader(inputs.pursuit);
}

unsigned RoadblockDistanceChance(math::Calculation distance, float maximumDistance,
                                 const volatile float& scale) {
    const float chance = math::WithPrecision([&]<class Real>() {
        const Real factor = static_cast<Real>(scale) / static_cast<Real>(maximumDistance);
        return static_cast<float>(factor *
                                  (static_cast<Real>(maximumDistance) - static_cast<Real>(distance)));
    });
    return std::bit_cast<unsigned>(chance);
}

int RequestRoadblockDecision(const RoadblockDecisionQueries& queries, volatile float& delay,
                             volatile unsigned char& ready, unsigned& chanceWord) {
    void* leader = queries.selectLeader(queries.pursuit);
    if (!leader)
        return 0;

    const auto wait = sim::SimulationRandom::Shared().FloatRange(4.0f);
    const float nextDelay = math::WithPrecision(
        [&]<class Real>() { return static_cast<float>(static_cast<Real>(wait) + Real(8)); });
    const auto previousReady = ready;
    void* table = queries.modeTable(queries.pursuit);
    delay = nextDelay;
    const auto mode = queries.mode(queries.pursuit, table);
    const unsigned chance = queries.chance(queries.pursuit, leader, mode);
    chanceWord = chance;
    const auto roll = sim::SimulationRandom::Shared().FloatRange(100.0f);
    ready = !(roll >= std::bit_cast<float>(chance));
    return previousReady ? 4 : 0;
}
} // namespace nfs::ai
