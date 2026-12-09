#include "game/nis/nisactivity.h"

#include "core/hook.h"
#include "game/memory/pools/fast_memory.h"

namespace nfs::nis {
void NISCarTree::Destroy() {
    auto* const sentinel = head;
    auto* const first = sentinel->left;
    unsigned erased = 0u;
    RemoveRange(&erased, first, sentinel);
    auto* const remaining = head;
    if (remaining != nullptr) memory::FastMem::Global().Free(remaining, 0x18u, nullptr);
    head = nullptr;
    count = 0u;
}
void NFS_THISCALL NISCarTree_Destroy(NISCarTree* tree) { tree->Destroy(); }
}  // namespace nfs::nis

NFS_BIND_CODE(0x006fcdd0, nfs::nis::NISCarTree_Destroy);
NFS_DIAGNOSTIC_CODE(0x006fcdd0, nfs::nis::NISCarTree_Destroy);
