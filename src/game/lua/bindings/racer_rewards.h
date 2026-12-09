#pragma once

#include "core/original.h"

namespace nfs::lua {

// Script-facing rewards. Numeric points travel as their original F32 word.
class RacerRewards {
public:
    static void AwardPoints(void* racer, unsigned points);
    static void AwardPlayerBounty(unsigned amount);
    static unsigned PlayerBounty();

private:
    static void AwardPointsIncoming(const volatile unsigned* arguments);
    static void AwardBountyIncoming(const volatile unsigned* amount);
    static void* FirstPlayerSimable();
    static int PlayerIndex(void* simable);
    static void* ProfileAt(int index);
    static void AccumulatePoints(void* info, unsigned points);
    static void PulsePlayerReward(void* racer);
    static void PublishBounty(void* simable, void* bank);
};

} // namespace nfs::lua
