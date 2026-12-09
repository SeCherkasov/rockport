#include "game/memory/byte_memory.h"
#include "core/hook.h"
#include "core/opaque.h"

namespace nfs::memory {
int Compare(const void* left, const void* right, unsigned count) {
    auto* first = static_cast<const unsigned char*>(left);
    auto* second = static_cast<const unsigned char*>(right);
    while (count != 0) {
        const unsigned char a = *first;
        const unsigned char b = *second;
        if (a != b)
            return a < b ? -1 : 1;
        first = Opaque(first + 1);
        second = Opaque(second + 1);
        --count;
    }
    return 0;
}
} // namespace nfs::memory
NFS_BIND_CODE(0x007e24a0, nfs::memory::Compare);
NFS_DIAGNOSTIC_CODE(0x007e24a0, nfs::memory::Compare);
