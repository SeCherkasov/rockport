#include "core/hook.h"
#include "core/original.h"

// SetIfEnabled, zGameplay.obj.

namespace nfs::race {
// 0x005E7550: store a word attribute by hash on the object in
// ecx, thiscall (key, source, index), `ret 0xc`.
using Put5e9a10Fn = unsigned NFS_THISCALL(void* self, unsigned key,
                                          const unsigned* source,
                                          unsigned index);

// 0x005E9A40 (key 0x777ECE27 through 0x005E7550), 36 bytes. Stores `value`, or 0 when
// `enabled` (a byte) is clear, from the argument slot itself; the object
// in ecx rides straight through and the store's answer is returned.
// Thiscall, `ret 0x8`.
template <unsigned Key, unsigned Put>
unsigned NFS_THISCALL SetIfEnabled_5e9a10(void* self, unsigned char enabled,
                                          unsigned value) {
    if (enabled == 0) {
        value = 0u;
    }
    return ::nfs::CodeAt<Put5e9a10Fn>(Put)(self, Key, &value, 0u);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005e9a40,
            nfs::race::SetIfEnabled_5e9a10<0x777ece27u, 0x005e7550u>);
NFS_DIAGNOSTIC_CODE(0x005e9a40,
            nfs::race::SetIfEnabled_5e9a10<0x777ece27u, 0x005e7550u>);
