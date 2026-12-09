#include "game/world/roads/wroadnav.h"

#include "core/hook.h"
#include "game/world/roads/road_segment_profiles.h"
#include "game/world/roads/road_navigator_placement.h"
#include <bit>

namespace nfs::world {
struct WRoadNav::SegmentPlacement {
    const unsigned char* segment;
};

void WRoadNav::RebuildSegmentPlacement(SegmentPlacement& placement, volatile unsigned* words) {
    auto* const segment = const_cast<unsigned char*>(placement.segment);
    SetBoundPos(segment, words[0], 0);
    // The first provider can change the actual far-width word.
    SetBoundPos(segment, words[1], 1);
    SetControlPos(segment, 1);
    SetControlPos(segment, 0);
    RebuildSplines(segment);
    EvaluateSplines(segment);
    CookieTrail* const trail = *static_cast<CookieTrail* volatile*>(&cookieTrail);
    if (trail != nullptr) {
        *static_cast<volatile int*>(&trail->count) = 0;
        *static_cast<volatile int*>(&trail->lastIndex) = -1;
    }
    *static_cast<volatile int*>(&field_4) = 0;
    UpdateCookieTrail(0x40400000u);
}

void WRoadNav::InitializeSegmentArguments(WRoadNav* navigator, volatile unsigned* words) {
    RoadPlacementView output{&navigator->segmentIndex,&navigator->field_50,
        &navigator->field_2c0,&navigator->segmentEnd,&navigator->field_2c1,
        &navigator->field_2c3,&navigator->segmentProgress,navigator->segmentDirection,
        navigator->segmentNearEnd,navigator->segmentFarEnd,&navigator->laneOffset,
        &navigator->laneTarget,&navigator->laneStart};
    const short index=static_cast<short>(words[0]);
    const signed char lane=static_cast<signed char>(words[1]);
    const float progress=std::bit_cast<float>(static_cast<unsigned>(words[2]));
    const auto result=PlaceRoadNavigatorSegment(LegacyRoadProfiles(),output,index,lane,progress);
    words[0]=result.nearWord;words[1]=result.farWord;
    SegmentPlacement placement{result.segment};
    navigator->RebuildSegmentPlacement(placement, words);
}

void NFS_THISCALL WRoadNav::InitializeAtSegment(WRoadNav*, unsigned, unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[run]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
        : : [run] "i"(&InitializeSegmentArguments) : "memory");
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00777ab0, nfs::world::WRoadNav::InitializeAtSegment);
NFS_DIAGNOSTIC_CODE(0x00777ab0, nfs::world::WRoadNav::InitializeAtSegment);
