#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/voices/sample_registry.h"

// Remove, RemoveAll, zEAXSound.obj.

namespace nfs::audio {
namespace {using RemoveFn_4c6f80 = unsigned* NFS_THISCALL(void* table, void* value,
                                               unsigned index);

}  // namespace

// 0x004C6F80, 27 bytes. Removes this from the three indexed lists of the
// table 0x00913C50 (0x004C6E00, thiscall `ret 0x8`). Thiscall, `ret`.
void NFS_THISCALL RemoveAll_4c6f80(void* self) {
    for (unsigned index = 0u; index < sampleRegistryCount; ++index) {
        ::nfs::CodeAt<RemoveFn_4c6f80>(0x004c6e00u)(
            SampleRegistries(), self, index);
    }
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004C9690, 19 bytes. Removes this from indexed list `index` of the
// table 0x00913C50 (0x004C6E00); eax is its answer. Thiscall, one stack
// word, `ret 0x4`.
unsigned* NFS_THISCALL Remove_4c9690(void* self, unsigned index) {
    return ::nfs::CodeAt<RemoveFn_4c6f80>(0x004c6e00u)(
        SampleRegistries(), self, index);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
using RemoveFn_4c96b0 = unsigned* NFS_THISCALL(void* table, void* value,
                                               unsigned index);

}  // namespace

// 0x004C96B0, 27 bytes. Byte-for-byte twin of 0x004C6F80: removes this
// from the three indexed lists of 0x00913C50 (0x004C6E00, thiscall
// `ret 0x8`). Thiscall, `ret`.
void NFS_THISCALL RemoveAll_4c96b0(void* self) {
    for (unsigned index = 0u; index < sampleRegistryCount; ++index) {
        ::nfs::CodeAt<RemoveFn_4c96b0>(0x004c6e00u)(
            SampleRegistries(), self, index);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004c6f80, nfs::audio::RemoveAll_4c6f80);
NFS_DIAGNOSTIC_CODE(0x004c6f80, nfs::audio::RemoveAll_4c6f80);
NFS_BIND_CODE(0x004c9690, nfs::audio::Remove_4c9690);
NFS_DIAGNOSTIC_CODE(0x004c9690, nfs::audio::Remove_4c9690);
NFS_BIND_CODE(0x004c96b0, nfs::audio::RemoveAll_4c96b0);
NFS_DIAGNOSTIC_CODE(0x004c96b0, nfs::audio::RemoveAll_4c96b0);
