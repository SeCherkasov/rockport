#include "core/field.h"
#include "game/video/playback/movie_memory_hooks.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape22 {

// The report goes to whatever handler stands in 0x00909E54, with a fixed text,
// the caller's argument, two zeroes and the handler's own state behind it.
// The handler's own answer is passed back out: all three callers read eax
// straight after the call.
unsigned Report_7f823d(void* argument) {
    using Report = unsigned(const char*, void*, unsigned, unsigned, void*);
    return ::nfs::video::MovieAllocationHook<Report>()(
        reinterpret_cast<const char*>(NFS_AT_INT(sharedZeroSentinel)), argument, 0u, 0u,
        reinterpret_cast<void*>(::nfs::video::MovieMemoryHookState().context));
}

}  // namespace nfs::shape22

NFS_BIND_CODE(0x007f823d, nfs::shape22::Report_7f823d);
NFS_DIAGNOSTIC_CODE(0x007f823d, nfs::shape22::Report_7f823d);
NFS_BIND_CODE(0x007f9d09, nfs::shape22::Report_7f823d);
NFS_DIAGNOSTIC_CODE(0x007f9d09, nfs::shape22::Report_7f823d);
NFS_BIND_CODE(0x007fa3d4, nfs::shape22::Report_7f823d);
NFS_DIAGNOSTIC_CODE(0x007fa3d4, nfs::shape22::Report_7f823d);
NFS_BIND_CODE(0x007f84b0, nfs::shape22::Report_7f823d);
NFS_DIAGNOSTIC_CODE(0x007f84b0, nfs::shape22::Report_7f823d);
NFS_BIND_CODE(0x007f9d33, nfs::shape22::Report_7f823d);
NFS_DIAGNOSTIC_CODE(0x007f9d33, nfs::shape22::Report_7f823d);
NFS_BIND_CODE(0x007fa3fe, nfs::shape22::Report_7f823d);
NFS_DIAGNOSTIC_CODE(0x007fa3fe, nfs::shape22::Report_7f823d);
