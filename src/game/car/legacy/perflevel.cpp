#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/legacy/perflevel.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car



// PerfLevel, zPhysics.obj.

namespace nfs::car {
namespace {

}  // namespace

// 0x006794B0, 38 bytes. PerfLevel::Analyze: clears the ready byte +0x28,
// fetches the statistics for the handle (PerfStats::Fetch 0x00678CE0,
// thiscall on this, `ret 0xC`, with 0 and 0) and on success sets the byte
// again. thiscall, `ret 0x4`, the answer in al.
using Analyze6794b0FetchFn = bool NFS_THISCALL(void* self, void* handle,
                                               unsigned second,
                                               void* third);

bool NFS_THISCALL Analyze_6794b0(void* self, void* handle) {
    auto* const perf_level = static_cast<::nfs::car::PerfLevel*>(self);
    perf_level->field_28 = 0;
    if (!::nfs::CodeAt<Analyze6794b0FetchFn>(0x00678ce0u)(self, handle, 0,
                                                   nullptr)) {
        return false;
    }
    perf_level->field_28 = 1;
    return true;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006794b0, nfs::car::Analyze_6794b0);
NFS_DIAGNOSTIC_CODE(0x006794b0, nfs::car::Analyze_6794b0);
