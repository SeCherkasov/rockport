#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::anim {
int Print_492070(const char* format, ...);
}  // namespace nfs::anim
namespace nfs::dead {
void NFS_THISCALL PrintStats_4a08f0(void* self);
}  // namespace nfs::dead



// PrintAll, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

using PlainFn = void NFS_THISCALL(void* self);

}  // namespace

// 0x004A0AD0, 53 bytes. Print the count at +0x0 with the format 0x00895EF0
// (0x00492070, cdecl, variadic), then have every entry of the pointer
// array at +0x4 print itself (0x004A08F0, thiscall, bare `ret`); the count
// is read again each step. thiscall, bare `ret`.
using Print4a0ad0Fn = int(const char* format, ...);

void NFS_THISCALL PrintAll_4a0ad0(void* self) {
    ::nfs::Named<Print4a0ad0Fn>(&::nfs::anim::Print_492070)(
        reinterpret_cast<const char*>(NFS_AT(rdata_00895EF0)), At<int>(self, 0x0));
    void** entry = &At<void*>(self, 0x4);
    for (int index = 0; index < At<int>(self, 0x0); ++index, ++entry) {
        ::nfs::Named<PlainFn>(&::nfs::dead::PrintStats_4a08f0)(*entry);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004a0ad0, nfs::audio::PrintAll_4a0ad0);
NFS_DIAGNOSTIC_CODE(0x004a0ad0, nfs::audio::PrintAll_4a0ad0);
