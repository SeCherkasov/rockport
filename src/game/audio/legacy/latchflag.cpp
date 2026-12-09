#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// SetFlag, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// Shared by 0x004A1250, 0x004A74D0 and 0x004A7AD0: the byte argument is
// stored at `flag`; when the latched byte at `flag + 1` is still clear and
// the argument set, the object's vtable slot +0x3C (thiscall, no stack
// words) answers a key table, which is searched for key 1 (0x0048EB40,
// thiscall, `ret 0x4`, the half-word key in a by-value word); a found
// entry's low byte at +0x4 is latched.
using Latch4a1250Fn = void* NFS_THISCALL(void* self);
using Latch4a1250FindFn = unsigned char* NFS_THISCALL(void* table,
                                                      unsigned key);

inline void LatchFlag(void* self, unsigned flag, unsigned char on) {
    const bool latched = At<unsigned char>(self, flag + 1u) != 0u;
    At<unsigned char>(self, flag) = on;
    if (latched || on == 0u) {
        return;
    }
    void* const table = Slot<Latch4a1250Fn>(self, 0x3c)(self);
    if (table == nullptr) {
        return;
    }
    unsigned char* const entry =
        ::nfs::CodeAt<Latch4a1250FindFn>(0x0048eb40u)(table, 1u);
    if (entry != nullptr) {
        At<unsigned char>(self, flag + 1u) = At<unsigned char>(entry, 0x4);
    }
}

// 0x004A1250, 65 bytes. Flag byte at +0x14, latch at +0x15 (see
// LatchFlag). Thiscall, `ret 0x4` (vtable 0x00895DF0 slot 2).
void NFS_THISCALL SetFlag_4a1250(void* self, unsigned char on) {
    LatchFlag(self, 0x14u, on);
}

// 0x004A74D0, 65 bytes. Flag byte at +0x12, latch at +0x13 (see
// LatchFlag). Thiscall, `ret 0x4` (vtable 0x00895B20 slot 18).
void NFS_THISCALL SetFlag_4a74d0(void* self, unsigned char on) {
    LatchFlag(self, 0x12u, on);
}

// 0x004A7AD0, 65 bytes. Byte for byte 0x004A74D0 in another class. Thiscall,
// `ret 0x4` (vtable 0x00895BB0 slot 2).
void NFS_THISCALL SetFlag_4a7ad0(void* self, unsigned char on) {
    LatchFlag(self, 0x12u, on);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004a1250, nfs::audio::SetFlag_4a1250);
NFS_DIAGNOSTIC_CODE(0x004a1250, nfs::audio::SetFlag_4a1250);
NFS_BIND_CODE(0x004a74d0, nfs::audio::SetFlag_4a74d0);
NFS_DIAGNOSTIC_CODE(0x004a74d0, nfs::audio::SetFlag_4a74d0);
NFS_BIND_CODE(0x004a7ad0, nfs::audio::SetFlag_4a7ad0);
NFS_DIAGNOSTIC_CODE(0x004a7ad0, nfs::audio::SetFlag_4a7ad0);
