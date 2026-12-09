#pragma once
#if !defined(__i386__)
#include "game/world/collision/world_queries.h"
namespace nfs::world {
void* Construct_4048c0(void* self);
struct WCollisionMgr {
    explicit WCollisionMgr(const WorldQueryScene& world,unsigned char excluded=0):scene(world),filter(excluded){}
    const WorldQueryScene& scene;
    unsigned char filter;
    unsigned field_4=3;
    static int CheckSegment(void* self,const float* segment,void* info,unsigned flags);
    static unsigned char HeightAtPoint(const WorldQueryScene& scene,const float* point,float* height,float* normal);
};
}
#else

#include <cstddef>

#include "core/original.h"

namespace nfs::world {

// 0x004048C0: ECX is the result object (0x58 bytes), returned in EAX;
// no stack arguments, bare ret, no x87 result.
void* NFS_THISCALL Construct_4048c0(void* self);

// WCollisionMgr, as its methods read it. The word at +0x00 is read both
// as a byte and as a word (0x00763BB0, 0x0076C810, 0x00773170) and stays
// At<> in the bodies. The size is not known: the object lives on the
// callers' stacks.
struct WCollisionMgr {
    unsigned char pad_0[0x4];
    unsigned field_4;

    // 7854B0: ECX manager, three original homes, RET12 and full EAX=0/1.
    // Segment is two four-float points; result is a writable 0x58-byte record.
    static int NFS_THISCALL CheckSegment(
        void* self, const float* segment, void* info, unsigned flags);

    // 789870: stdcall3, RET12 and an AL answer. Quick height first, then a
    // vertical world-segment fallback; the incoming ECX is not an argument.
    static unsigned char NFS_STDCALL HeightAtPoint(
        const float* point, float* height, float* normal);

    // Manager in ECX; sink/origin/raw slack/last are four original homes.
    static void NFS_THISCALL GatherInstancesInSquare(
        void* self, void* sink, void* origin, unsigned slackBits, unsigned last);

private:
    struct CellGathering;
    struct SegmentQuery;
    static int QueryBorrowed(void* owner, void* original);
    static void GatherBorrowed(void* owner, void* original);
};

static_assert(offsetof(WCollisionMgr, field_4) == 0x4);

}  // namespace nfs::world

#endif
