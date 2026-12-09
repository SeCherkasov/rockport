#include "game/world/weather/time_of_day.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/dead/objects.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::world {
namespace {
template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00768CA0 reads the published word, independent of the pending mode.
unsigned TimeOfDay::Current() {
    return Global<const volatile unsigned>(NFS_AT(bss_009B3920));
}

// 0x00768CD0. One mark brought level with another, and only while the holder
// at 0x008F86E8 stands.
void TimeOfDay::Advance() {
    if (Global<const void*>(NFS_AT(data_008F86E8)) == nullptr) {
        return;
    }
    const unsigned value = Global<unsigned>(NFS_AT(bss_009B3924));
    if (NFS_OBJ(bss_009B3920) == value) {
        return;
    }
    NFS_OBJ(bss_009B3920) = value;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00768cd0, nfs::world::TimeOfDay::Advance);
NFS_DIAGNOSTIC_CODE(0x00768cd0, nfs::world::TimeOfDay::Advance);
