#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/render/ivisualtreatment.h"
#include "game/memory/allocation/heap.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"

// AccumulatePlanarPair, zWorld.obj.

namespace nfs::math {void AccumulateScaledPlanarRows(float* destination, const float* source,
                                float scale);
}  // namespace nfs::math

namespace nfs::attrib::visual_look {

namespace {
// A .rdata word the original names as a float operand.
float Constant(unsigned address) { return *::nfs::OpaqueAt<float>(address); }

void FillDwords(void* destination, unsigned value, unsigned count) {
    __asm__ __volatile__("rep stosl"
                         : "+D"(destination), "+c"(count)
                         : "a"(value)
                         : "memory");
}

}  // namespace

// 0x0073E090, 0x0073E110, 0x0073E180 and 0x0073E240 are one family: the same
// two sub-objects at +0x184 and +0x198, each weighted by its own number and
// added into the caller's buffer, which is cleared first. They differ only in
// how much they clear and how much they add.
//
// The weight is tested against zero with `fucompp` and `test ah,0x44`, and by
// parity `jnp` is taken only on equal -- so the term is skipped when the
// weight is exactly zero and taken otherwise, a number that is not a number
// included. That is `weight != 0.0f` in C, and it is written that way.
//
// 0x0073E240 is the odd one: it takes the second row as a fifth argument
// instead of asking the getter for it, and `ret 0x14` says so.

// 0x0073E090, thiscall, `ret 0x10`. Sixteen words cleared, and each term
// added through the shared planar accumulator.
void NFS_THISCALL AccumulatePlanarPair(IVisualTreatment* treatment, float* result, float first,
                                       float second, ChannelGetter* get) {
    FillDwords(result, 0, 0x10);
    if (first != Constant(NFS_AT_INT(sharedFloatZero))) {
        ::nfs::math::AccumulateScaledPlanarRows(
            result, get(&treatment->field_184), first);
    }
    if (second != Constant(NFS_AT_INT(sharedFloatZero))) {
        ::nfs::math::AccumulateScaledPlanarRows(
            result, get(&treatment->field_198), second);
    }
}

}  // namespace nfs::attrib::visual_look

NFS_BIND_CODE(0x0073e090, nfs::attrib::visual_look::AccumulatePlanarPair);
NFS_DIAGNOSTIC_CODE(0x0073e090, nfs::attrib::visual_look::AccumulatePlanarPair);
