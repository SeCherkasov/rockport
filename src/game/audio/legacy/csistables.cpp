#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/audio/original_data/objects.h"

// Remaining module table write and signed scale operation.

namespace nfs::audio {
// 0x008320A7, 16 bytes. Stores `value` in slot `index` of the word table
// at 0x009C29F8; eax is left holding the index. cdecl, two words, `ret`.
int SetEntry_8320a7(unsigned value, int index) {
    ::nfs::OpaqueAt<unsigned>(NFS_AT(bss_009C29F8))[index] = value;
    return index;
}


// 0x00832A3E, 30 bytes. `total` divided by `step` (signed `idiv`); when
// `scale` is above the remainder (unsigned `jbe` at 0x00832A4B) the answer
// is quotient times scale plus remainder, otherwise quotient plus one
// times scale. Called from 0x00832A5C, which keeps the first answer in ecx
// across the second call: the original never writes ecx, and the thunk
// below stands on it. cdecl, three words, `ret`.
int Scale_832a3eBody(unsigned scale, int total, int step) {
    const int quotient = total / step;
    const int remainder = total % step;
    if (scale <= static_cast<unsigned>(remainder)) {
        return static_cast<int>((quotient + 1) * scale);
    }
    return static_cast<int>(quotient * scale + remainder);
}

NFS_KEEP_ECX_CDECL_R(3, int, Scale_832a3e, (unsigned, int, int),
                     Scale_832a3eBody)

}  // namespace nfs::audio

NFS_BIND_CODE(0x008320a7, nfs::audio::SetEntry_8320a7);
NFS_DIAGNOSTIC_CODE(0x008320a7, nfs::audio::SetEntry_8320a7);
NFS_BIND_CODE(0x00832a3e, nfs::audio::Scale_832a3e);
NFS_DIAGNOSTIC_CODE(0x00832a3e, nfs::audio::Scale_832a3e);
