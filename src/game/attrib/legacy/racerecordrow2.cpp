#include "game/race/racers/racer_info.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep09 {
long double NFS_THISCALL BlendByFlag_5ddec0(void* self);
}  // namespace nfs::sweep09



// zFe2.obj: the time of the timer held at +0x14C. Reached by 0x005E31D0
// (itself reached from attrib/standings.cpp), 0x005E92E0
// (race/racerstep.cpp) and 0x00602320 (attrib/racerecordrow.cpp). Next to
// attrib/racerecordrow.cpp.

namespace nfs::attrib {

// 0x005DDEC0 (time/blendbyflag.cpp, BlendByFlag_5ddec0; GTimer::GetTime
// in the reference map): thiscall, bare `ret`, answers wide in st(0).
using Time565f20Fn = long double NFS_THISCALL(void* timer);

// 0x00565F20, 12 bytes. 0x005DDEC0 on this+0x14C; its st(0) is the answer,
// still wide. Thiscall, `ret`.
long double NFS_THISCALL Time_565f20(void* self) {
    return static_cast<race::RacerInfo*>(self)->raceTimer.Elapsed();
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00565f20, nfs::attrib::Time_565f20);
NFS_DIAGNOSTIC_CODE(0x00565f20, nfs::attrib::Time_565f20);
