#pragma once

namespace nfs::race {
struct RacerInfo;
// The rank query is a required game provider, invoked in comparison order.
struct RacerStandingsQueries {
    void* context;
    float (*rank)(void*, RacerInfo*);
};
} // namespace nfs::race
