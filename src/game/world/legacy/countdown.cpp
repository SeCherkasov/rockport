#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

// CountDown, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace
// 0x00733420, 107 bytes. Counts the timer at +0xEC down: only when it is
// strictly above 0.0 (mask 0x41 with `jne` at 0x00733434; unordered stays)
// the frame time 0x009259BC is taken off and the rounded result stored
// (`fst` at 0x00733442). The WIDE difference is compared: at or below 0.0
// (mask 0x41 with `jp` at 0x00733453 -- greater and unordered leave) the
// timer is cleared, and a callback at +0x100 is called once with +0x104
// (cdecl) and both words are cleared. Thiscall, bare `ret`.
using Timer733420CallbackFn = void(void* context);

void NFS_THISCALL CountDown_733420(void* self) {
    if (!(At<float>(self, 0xec) > 0.0f)) {
        return;
    }
    const long double left = static_cast<long double>(At<float>(self, 0xec)) -
                             NFS_OBJ(bss_009259BC);
    At<float>(self, 0xec) = static_cast<float>(left);
    if (!(left <= 0.0L)) {
        return;
    }
    At<float>(self, 0xec) = 0.0f;
    Timer733420CallbackFn* const callback =
        At<Timer733420CallbackFn*>(self, 0x100);
    if (callback != nullptr) {
        callback(At<void*>(self, 0x104));
        At<void*>(self, 0x100) = nullptr;
        At<void*>(self, 0x104) = nullptr;
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00733420, nfs::world::CountDown_733420);
NFS_DIAGNOSTIC_CODE(0x00733420, nfs::world::CountDown_733420);
