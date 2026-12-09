#include "game/race/racers/racer_info.h"
#include "game/race/racers/racer_standings.h"
#include "game/sim/clock.h"
#include "core/original.h"

namespace nfs::race {
namespace {
// This comparator's timer query has a float contract, distinct from the
// wide Timer::Elapsed used by its other callers. Keep the original narrowing.
float Elapsed(RacerInfo* racer) {
    return static_cast<float>(racer->raceTimer.Elapsed());
}
#if !defined(__x86_64__)
float Rank(void*, RacerInfo* racer) {
    return CodeAt<float NFS_THISCALL(void*)>(0x00565f20u)(racer);
}
#endif
}

// Original entry: 0x005E31D0. Preserve the class precedence and query order.
bool RacerInfo::Precedes(RacerInfo* other, const RacerStandingsQueries& queries) {
    if (finished != 0) {
        if (other->finished != 0) {
            const float mine = Elapsed(this);
            return mine > Elapsed(other);
        }
        return false;
    }
    if (other->finished != 0) {
        return true;
    }

    if (stopFlags[0] != 0 && other->stopFlags[0] != 0) {
        const float mine = queries.rank(queries.context, this);
        return queries.rank(queries.context, other) > mine;
    }
    if (stopFlags[2] != 0 && other->stopFlags[2] != 0) {
        const float mine = queries.rank(queries.context, this);
        return queries.rank(queries.context, other) > mine;
    }
    if (stopFlags[1] != 0 && other->stopFlags[1] != 0) {
        const float mine = queries.rank(queries.context, this);
        return queries.rank(queries.context, other) > mine;
    }
    if (unk_190 != 0 && other->unk_190 != 0) {
        return distancePercent > other->distancePercent;
    }

    if (stopFlags[0] != 0) {
        return true;
    }
    if (stopFlags[2] != 0) {
        return true;
    }
    if (stopFlags[1] != 0) {
        return true;
    }
    if (other->stopFlags[0] != 0) {
        return false;
    }
    if (other->stopFlags[2] != 0) {
        return false;
    }
    if (other->stopFlags[1] != 0) {
        return false;
    }
    if (lapIndex != other->lapIndex) {
        return lapIndex < other->lapIndex;
    }
    return distancePercent < other->distancePercent;
}
#if !defined(__x86_64__)
bool RacerInfo::Precedes(RacerInfo* other) {
    const RacerStandingsQueries queries{nullptr, Rank};
    return Precedes(other, queries);
}
#endif
}  // namespace nfs::race
