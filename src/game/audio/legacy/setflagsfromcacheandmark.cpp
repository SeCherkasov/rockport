#include "game/time/published_clock_ticks.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// SetFlagsFromCacheAndMark, zSpeech.obj.

namespace nfs::sweep03 {

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}
}  // namespace
void NFS_THISCALL SetFlagsFromCacheAndMark(void* self, unsigned /*unused*/) {
    unsigned flags = At<unsigned>(self, 0x24);
    if ((flags & 0x40000u) == 0 && (flags & 0x88u) == 0) {
        At<unsigned>(self, 0x18) = *reinterpret_cast<unsigned*>(NFS_AT_INT(publishedWorldClockTicks));
        At<unsigned>(self, 0x24) |= 0x40000u;
    }
    At<unsigned>(self, 0x24) |= 0x8u;
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x00700b90, nfs::sweep03::SetFlagsFromCacheAndMark);
NFS_DIAGNOSTIC_CODE(0x00700b90, nfs::sweep03::SetFlagsFromCacheAndMark);
