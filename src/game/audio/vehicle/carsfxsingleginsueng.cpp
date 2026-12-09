#include "game/audio/banks/stream_bank.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/audio/legacy/audiomem.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::straight {
}  // namespace nfs::straight



// CARSFX_SingleGinsuEng, zEAXSound2.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using PlainFn = void* NFS_THISCALL (void* self);
// 0x004AC040, AudioAlloc: thiscall, `ret 0xc` (bytes, name, flag).
using PoolAllocFn = void* NFS_THISCALL(void* pool, unsigned bytes,
                                       const char* name, unsigned flag);

}  // namespace

// 0x004F7EC0, 70 bytes. Create an engine sound object: 0x90 bytes from
// the audio pool 0x00912840 (AudioAlloc 0x004AC040) under the name held
// at 0x008EFB40, flag 1 when the argument is set; construct it
// (0x004F5CE0, thiscall, bare `ret`) and give it vtable 0x008995C8.
// Null when the pool is out. cdecl, bare `ret`.
void* Create_4f7ec0(int shared) {
    void* const block = ::nfs::CodeAt<PoolAllocFn>(0x004ac040u)(
        ::nfs::audio::kPool, 0x90u,
        Global<const char*>(NFS_AT(data_008EFB40)), shared != 0 ? 1u : 0u);
    if (block == nullptr) {
        return nullptr;
    }
    static_cast<StreamBank*>(block)->Construct();
    At<unsigned>(block, 0x0) = NFS_AT(rdata_008995C8);
    return block;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004f7ec0, nfs::audio::Create_4f7ec0);
NFS_DIAGNOSTIC_CODE(0x004f7ec0, nfs::audio::Create_4f7ec0);
