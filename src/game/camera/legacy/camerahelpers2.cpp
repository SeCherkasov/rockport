#include "game/sim/cinematic_storage.h"
#include "game/camera/controllers/ice_manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::camera {
}  // namespace nfs::camera



// Construct, Destroy, FindValue, Forward and others, zCamera.obj.

namespace nfs::camera {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::camera

namespace nfs::camera {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace
}  // namespace nfs::camera

namespace nfs::camera {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
// Slot +0x48 of the object at 0x009885C8: thiscall, no stack words.
using Slot478960Fn = int NFS_THISCALL(void* self);

}  // namespace

// 0x00478960, 18 bytes. Slot +0x48 of the object at 0x009885C8 (a tail
// jump), or 0 without it. Cdecl, no arguments, bare `ret`.
int Query_478960() {
    void* const object = Global<void*>(::nfs::sim::CinematicDirectorAddress());
    if (object == nullptr) {
        return 0;
    }
    return Slot<Slot478960Fn>(object, 0x48)(object);
}

}  // namespace nfs::camera

namespace nfs::camera {
namespace {// Slot +0x5C of the same object: thiscall, one stack word.
using Slot4789a0Fn = void NFS_THISCALL(void* self, unsigned value);

}  // namespace

// 0x004789A0, 21 bytes. Hands `value` to slot +0x5C of the object at
// 0x009885C8 when there is one. Cdecl, one word, bare `ret`.
void Set_4789a0(unsigned value) {
    void* const object = Global<void*>(::nfs::sim::CinematicDirectorAddress());
    if (object != nullptr) {
        Slot<Slot4789a0Fn>(object, 0x5c)(object, value);
    }
}

}  // namespace nfs::camera

namespace nfs::camera {
// 0x0047B4F0, 45 bytes. Reports the object at +0x24 through `out` when
// `out` is given, then, if that object exists, forwards (a, b, 0) to its
// thiscall 0x0047B150 (`ret 0xc`) and answers its eax; 0 otherwise.
// Thiscall, three stack words, `ret 0xc`.
using Forward47b4f0Fn = int NFS_THISCALL(void* self, unsigned a, unsigned b,
                                         unsigned zero);

int NFS_THISCALL Forward_47b4f0(void* self, void** out, unsigned a,
                                unsigned b) {
    if (out != nullptr) {
        *out = At<void*>(self, 0x24u);
    }
    void* const inner = At<void*>(self, 0x24u);
    if (inner == nullptr) {
        return 0;
    }
    return ::nfs::CodeAt<Forward47b4f0Fn>(0x0047b150u)(inner, a, b, 0u);
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x00478960, nfs::camera::Query_478960);
NFS_DIAGNOSTIC_CODE(0x00478960, nfs::camera::Query_478960);
NFS_BIND_CODE(0x004789a0, nfs::camera::Set_4789a0);
NFS_DIAGNOSTIC_CODE(0x004789a0, nfs::camera::Set_4789a0);
NFS_BIND_CODE(0x0047B4F0, nfs::camera::Forward_47b4f0);
NFS_DIAGNOSTIC_CODE(0x0047B4F0, nfs::camera::Forward_47b4f0);
