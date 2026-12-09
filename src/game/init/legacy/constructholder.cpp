#include "game/time/published_clock_ticks.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// ConstructHolder, zEAXSound.obj.

namespace nfs::init {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}
template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00627980. A byte and three words cleared, and the last of them taken from
// the global at 0x00925B14 straight after. The original clears +0x4C twice
// over; nothing reads it in between.
void NFS_THISCALL ConstructHolder_627980(void* self) {
    At<unsigned char>(self, 0x0) = 0u;
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x48) = 0u;
    At<unsigned>(self, 0x4c) = 0u;
    At<unsigned>(self, 0x4c) = Global<unsigned>(NFS_AT(publishedWallClockTicks));
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00627980, nfs::init::ConstructHolder_627980);
NFS_DIAGNOSTIC_CODE(0x00627980, nfs::init::ConstructHolder_627980);
