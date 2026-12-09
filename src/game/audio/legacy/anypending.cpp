#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int NFS_THISCALL Guarded_83198b(void* self, void* argument);
}  // namespace nfs::audio



// AnyPending, zEAXSound.obj.

namespace nfs::audio {
// 0x004AD5A0, 37 bytes. Look 0x008F0230 up in the list at 0x00914934 and
// 0x008F0238 in the list at 0x0091491C (0x0083198B, thiscall, `ret 0x4`)
// and answer both answers or-ed. cdecl, bare `ret`.
using Any4ad5a0Fn = int NFS_THISCALL(void* list, void* request);

int AnyPending_4ad5a0() {
    const int first = ::nfs::Named<Any4ad5a0Fn>(&::nfs::audio::Guarded_83198b)(
        reinterpret_cast<void*>(NFS_AT(bss_00914934)),
        reinterpret_cast<void*>(NFS_AT(data_008F0230)));
    const int second = ::nfs::Named<Any4ad5a0Fn>(&::nfs::audio::Guarded_83198b)(
        reinterpret_cast<void*>(NFS_AT(bss_0091491C)),
        reinterpret_cast<void*>(NFS_AT(data_008F0238)));
    return second | first;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ad5a0, nfs::audio::AnyPending_4ad5a0);
NFS_DIAGNOSTIC_CODE(0x004ad5a0, nfs::audio::AnyPending_4ad5a0);
