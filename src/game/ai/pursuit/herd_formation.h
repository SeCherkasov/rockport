#pragma once

#include <cstddef>

namespace nfs::ai {

// Only the prefix observed by UpdateRoadSpread is known; no total size claim.
struct HerdFormation {
    struct Member {
        volatile float roadOffset;
        unsigned char unk_04[0x1c];
    };

    unsigned char unk_00[0x14];
    Member* volatile firstMember;
    Member* volatile lastMember;

    void UpdateRoadSpread(void* pursuit);

private:
    struct RoadSpread;
    static void RunRoadSpread(void* payload);
    static void ReleaseRoadSpread(void* payload);
    static void ProjectLeader(RoadSpread& spread);
    static void SelectRoadEdge(RoadSpread& spread);
    void PublishRoadSpread(const RoadSpread& spread);
};
static_assert(sizeof(HerdFormation::Member) == 0x20);
static_assert(offsetof(HerdFormation::Member, roadOffset) == 0);
static_assert(offsetof(HerdFormation, firstMember) == 0x14);
static_assert(offsetof(HerdFormation, lastMember) == 0x18);

}  // namespace nfs::ai
