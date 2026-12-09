#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/video/vp6/vp6_block_filter_scratch.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
}  // namespace nfs::video



// RunPasses, EA library unit 15.

namespace nfs::video {
// 0x007FDAB0, 56 bytes. Runs the two passes 0x007FD9EA and 0x007FDA46
// (cdecl, seven words each) over the work area 0x009C1950: the first with
// arguments 1 and 3, steps 1, 9 and 8 and argument 4; the second with
// argument 2, four eights and argument 5. cdecl, ret.
using Pass7fdab0Fn = void(int a1, int a2, int a3, int a4, int a5, int a6,
                          int a7);

void RunPasses_7fdab0(int source, int target, int third, int fourth,
                      int fifth) {
    const int area = reinterpret_cast<int>(Vp6BlockFilterScratch());
    ::nfs::CodeAt<Pass7fdab0Fn>(0x007fd9eau)(source, area, third, 1, 9, 8, fourth);
    ::nfs::CodeAt<Pass7fdab0Fn>(0x007fda46u)(area, target, 8, 8, 8, 8, fifth);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fdab0, nfs::video::RunPasses_7fdab0);
NFS_DIAGNOSTIC_CODE(0x007fdab0, nfs::video::RunPasses_7fdab0);
