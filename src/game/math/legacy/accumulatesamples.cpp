#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// AccumulateSamples, zMisc.obj.

namespace nfs::math {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00659AE0 -- thiscall, one stack argument, `ret 4`. Answers the address of
// three floats.
using SampleFn = const float* NFS_THISCALL(void* self, float at);
// 0x0045F640 -- cdecl, four arguments, `ret`. Writes three floats:
// out = left + right * weight. Its first two arguments may be the same
// address, which is what the original does here.
using AccumulateFn = float* (float* out, const float* left, const float* right,
                          unsigned weight);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00659CE0 -- weigh four samples of the curve around one point and hand the
// answer back through the caller's three floats.
//
// thiscall, six stack arguments, `ret 0x18`.
//
// The four samples are taken at t - 0x0089096C, t, t + 0x0089096C and
// t + 0x00890D3C, and each is three floats. The first is scaled by the second
// float argument outright; the other three are weighed in by 0x0045F640, one
// weight each, with the running total as both its source and its destination.
// That in-place call is the original's arrangement and 0x0045F640 is written
// for it -- it reads +0x04 and +0x08 of the source before it writes anything
// -- so it is reproduced literally rather than routed through a copy.
//
// The three weights are passed through as the words they are: whether the
// callee reads them as floats does not matter here, because the same four
// bytes go on the stack either way and nothing in this function looks at them.
//
// The running total is sixteen bytes of frame, aligned to sixteen the way the
// original aligns it, though only the first three floats are ever touched.
// ---------------------------------------------------------------------------
void NFS_THISCALL AccumulateSamples_659ce0(void* self, float* out, float at,
                                           float scale, unsigned first,
                                           unsigned second, unsigned third) {
    const float* const start = ::nfs::CodeAt<SampleFn>(0x00659ae0u)(
        self, at - NFS_OBJ(sharedUnitAndBaseInterface, .unity));

    alignas(16) float total[4];
    total[0] = start[0] * scale;
    total[1] = start[1] * scale;
    total[2] = start[2] * scale;

    ::nfs::CodeAt<AccumulateFn>(0x0045f640u)(
        total, total, ::nfs::CodeAt<SampleFn>(0x00659ae0u)(self, at), first);
    ::nfs::CodeAt<AccumulateFn>(0x0045f640u)(
        total, total,
        ::nfs::CodeAt<SampleFn>(0x00659ae0u)(
            self, at + NFS_OBJ(sharedUnitAndBaseInterface, .unity)),
        second);
    ::nfs::CodeAt<AccumulateFn>(0x0045f640u)(
        total, total,
        ::nfs::CodeAt<SampleFn>(0x00659ae0u)(
            self, at + NFS_OBJ(earlySharedFloatTwo)),
        third);

    out[0] = total[0];
    out[1] = total[1];
    out[2] = total[2];
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00659ce0, nfs::math::AccumulateSamples_659ce0);
NFS_DIAGNOSTIC_CODE(0x00659ce0, nfs::math::AccumulateSamples_659ce0);
